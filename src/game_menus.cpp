// lrb - ways out of the game (game_menus.h, docs/menus.md).
//
// The game's menus are Milo scripts (.dta), stored parsed in the archives (.dtb). The option is added to them as data:
// - fusion/ui/gen/pause.dtb: the pause menu shows a list of commands (pause_commands) on seven buttons made for it, five
//   in use at most: brickband_exit is one more, asked about on the game's own screen (confirm_quit_screen).
// - fusion/ui/main/gen/main_menu.dtb: the main menu's scene has a button a row; the script makes one more, under the last.
// - the locale.dtb of each language: the texts, by their tokens.
// The scripts end in {exit}, a function of the engine's (sub_82306428) that is hooked here.
//
// The changed files go into an archive of their own, gen/main_xbox_3.ark, with a copy of the archives' table
// (gen/main_xbox.hdr, see ark.cpp) whose entries for them point there. The executable has the SHA-1 of each of its scripts
// and shows a disc error for one that differs (sub_8221C410): these files alone are let through.

#include "game_menus.h"

#include "ark.h"

#include <rex/cvar.h>
#include <rex/hook.h>
#include <rex/logging.h>
#include <rex/ppc/context.h>
#include <rex/system/kernel_state.h>
#include <rex/system/xmemory.h>
#include <rex/ui/overlay/quit_prompt.h>

#include <atomic>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

REXCVAR_DEFINE_STRING(lrb_test_stage, "", "LRB", "For tests: the stage quickplay uses, by its file (big_club/moon/moon.milo)");
REXCVAR_DEFINE_BOOL(lrb_test_win, false, "LRB", "For tests: Resume in the pause menu wins the song");
REXCVAR_DEFINE_BOOL(lrb_exit_option, true, "LRB",
                    "\"Exit game\" in the game's pause and main menus (applies at the next start)");

namespace {

// --- Parsed scripts ---

enum NodeType : int32_t { kInt = 0, kFloat = 1, kVar = 2, kSymbol = 5, kEndif = 9, kArray = 16, kCommand = 17, kString = 18, kProperty = 19, kIfndef = 35 };

struct Node {
  int32_t type = kInt;
  uint32_t value = 0;         // kInt, kFloat and the markers
  std::string text;           // the ones with a text
  std::vector<Node> nodes;    // the arrays
  int32_t line = 0;

  bool IsArray() const { return type == kArray || type == kCommand || type == kProperty; }
  bool Is(std::string_view symbol) const { return type == kSymbol && text == symbol; }
  bool Starts(std::string_view symbol) const { return IsArray() && !nodes.empty() && nodes[0].Is(symbol); }
};

bool HasText(int32_t type) { return type == kVar || type == kSymbol || type == 7 || type == kString || (type >= 32 && type <= 35); }

class Parser {
 public:
  explicit Parser(const std::vector<uint8_t>& data) : data_(data) {}
  bool Array(Node& array) {
    const int16_t count = Value<int16_t>();
    array.line = Value<int32_t>();
    if (count < 0) ok_ = false;
    for (int i = 0; ok_ && i < count; ++i) {
      Node node;
      node.type = Value<int32_t>();
      if (node.IsArray()) {
        if (++depth_ > 200 || !Array(node)) ok_ = false;
        --depth_;
      } else if (HasText(node.type)) {
        const uint32_t length = Value<uint32_t>();
        if (length > data_.size() - at_) return ok_ = false;
        node.text.assign(reinterpret_cast<const char*>(data_.data()) + at_, length);
        at_ += length;
      } else if (node.type == kInt || node.type == kFloat || node.type == 6 || node.type == 8 || node.type == kEndif || node.type == 36) {
        node.value = Value<uint32_t>();
      } else {
        ok_ = false;
      }
      array.nodes.push_back(std::move(node));
    }
    return ok_;
  }
  uint8_t Byte() { return Value<uint8_t>(); }
  bool AtEnd() const { return at_ == data_.size(); }

 private:
  template <typename T>
  T Value() {
    T value{};
    if (sizeof(T) > data_.size() - at_) {
      ok_ = false;
      return value;
    }
    std::memcpy(&value, data_.data() + at_, sizeof(T));
    at_ += sizeof(T);
    return value;
  }
  const std::vector<uint8_t>& data_;
  size_t at_ = 0;
  int depth_ = 0;
  bool ok_ = true;
};

template <typename T>
void Put(std::vector<uint8_t>& out, T value) {
  const auto* bytes = reinterpret_cast<const uint8_t*>(&value);
  out.insert(out.end(), bytes, bytes + sizeof(T));
}

void Write(std::vector<uint8_t>& out, const Node& array) {
  Put(out, int16_t(array.nodes.size()));
  Put(out, array.line);
  for (const Node& node : array.nodes) {
    Put(out, node.type);
    if (node.IsArray()) {
      Write(out, node);
    } else if (HasText(node.type)) {
      Put(out, uint32_t(node.text.size()));
      out.insert(out.end(), node.text.begin(), node.text.end());
    } else {
      Put(out, node.value);
    }
  }
}

// A piece of script as text: (array) {command} [property] "string" $variable symbol 1.
std::vector<Node> Script(std::string_view text) {
  std::vector<std::vector<Node>> stack(1);
  std::vector<int32_t> types;
  for (size_t i = 0; i < text.size();) {
    const char c = text[i];
    if (c == ' ' || c == '\n') {
      ++i;
    } else if (c == '(' || c == '{' || c == '[') {
      types.push_back(c == '(' ? kArray : c == '{' ? kCommand : kProperty);
      stack.emplace_back();
      ++i;
    } else if (c == ')' || c == '}' || c == ']') {
      Node node;
      node.type = types.back();
      node.nodes = std::move(stack.back());
      types.pop_back();
      stack.pop_back();
      stack.back().push_back(std::move(node));
      ++i;
    } else if (c == '"') {
      const size_t end = text.find('"', i + 1);
      stack.back().push_back({.type = kString, .text = std::string(text.substr(i + 1, end - i - 1))});
      i = end + 1;
    } else {
      size_t end = text.find_first_of(" \n(){}[]\"", i);
      if (end == std::string_view::npos) end = text.size();
      const std::string word(text.substr(i, end - i));
      if (word[0] == '$') {
        stack.back().push_back({.type = kVar, .text = word.substr(1)});
      } else if (word[0] >= '0' && word[0] <= '9' && word.find('.') == std::string::npos) {
        stack.back().push_back({.type = kInt, .value = uint32_t(std::stoi(word))});
      } else {
        stack.back().push_back({.type = kSymbol, .text = word});
      }
      i = end;
    }
  }
  return stack[0];
}

void Append(Node& array, std::string_view script) {
  for (Node& node : Script(script)) array.nodes.push_back(std::move(node));
}

// The first array under `node` for which `test` holds, itself included.
template <typename Test>
Node* Find(Node& node, const Test& test) {
  if (node.IsArray() && test(node)) return &node;
  for (Node& child : node.nodes) {
    if (!child.IsArray()) continue;
    if (Node* found = Find(child, test)) return found;
  }
  return nullptr;
}

Node* Entry(Node* array, std::string_view name) {
  if (!array) return nullptr;
  for (Node& node : array->nodes) {
    if (node.Starts(name)) return &node;
  }
  return nullptr;
}

Node* Object(Node& file, std::string_view name) {
  return Find(file, [&](const Node& n) { return n.Starts("new") && n.nodes.size() > 2 && n.nodes[2].Is(name); });
}

// --- The changes ---

bool ChangePause(Node& file) {
  Node* panel = Object(file, "pause_panel");
  Node* commands = Entry(panel, "pause_commands");
  Node* select = Entry(panel, "SELECT_MSG");
  Node* buttons = Entry(panel, "set_up_buttons");
  Node* quit = Entry(panel, "on_quit");
  if (!commands || commands->nodes.size() != 2 || !commands->nodes[1].IsArray() || !select || !buttons || !quit) return false;
  Node* chosen = Find(*select, [](const Node& n) { return n.Starts("switch"); });
  Node* added = Find(*buttons, [](const Node& n) {
    return n.Starts("switch") && n.nodes.size() > 1 && n.nodes[1].type == kVar && n.nodes[1].text == "command";
  });
  if (!chosen || !added) return false;
  commands->nodes[1].nodes.push_back({.type = kSymbol, .text = "brickband_exit"});
  Append(*added, "(brickband_exit {if {< [button_count] 7} {set $added TRUE}})");
  Append(*chosen, "(brickband_exit {set [exit_destination] brickband_exit} {set [resync_on_exit] FALSE}"
                  " {ui goto_screen {gamemode get confirm_quit_screen}})");
  std::vector<Node> leave = Script("{if {== [exit_destination] brickband_exit} {exit}}");
  quit->nodes.insert(quit->nodes.begin() + 1, leave[0]);
  if (REXCVAR_GET(lrb_test_win)) {
    Node* exit = Entry(panel, "exit");
    if (!exit) return false;
    Append(*exit, "{{beatmatch active_player 0} win 3}");
  }
  return true;
}

bool ChangeMain(Node& file) {
  Node* panel = Object(file, "main_menu_artwork");
  Node* enter = Entry(panel, "enter");
  Node* poll = Entry(panel, "poll");
  Node* select = Entry(panel, "SELECT_MSG");
  if (!enter || !poll || !select) return false;
  Node* chosen = Find(*select, [](const Node& n) { return n.Starts("switch"); });
  if (!chosen) return false;
  // The scene has a button for each row: another, a copy of the last one, as far below it as that is from the one before.
  // In every frame: the menu's entrance moves each row.
  std::string place;
  for (const char* axis : {"0", "1", "2"}) {
    place += std::string(" {- {* 2 {store.btn get_local_pos_index ") + axis + "}} {community.btn get_local_pos_index " + axis + "}}";
  }
  Append(*enter, "{unless {exists brickband_exit.btn}"
                 " {do ($button {new BandButton brickband_exit.btn})"
                 "  {$button set_type itc_avant_garde}"  // its font, which a copy does not load
                 "  {$button copy store.btn 0}"
                 "  {$button set_trans_parent {store.btn trans_parent}}"
                 "  {main_buttons.grp add_object $button}"
                 "  {$button set text_token brickband_exit}"
                 "  {{$button dir} sync_objects}"
                 "  {store.btn set nav_down $button}"
                 // Room for it over the bar at the bottom: the logo and the rows, a third of a row higher.
                 "  {main_panel.grp set_local_pos {main_panel.grp get_local_pos_index 0} {main_panel.grp get_local_pos_index 1}"
                 "   {+ {main_panel.grp get_local_pos_index 2} 20}}}}");
  Append(*poll, "{if {exists brickband_exit.btn} {brickband_exit.btn set_local_pos" + place + "}}");
  Append(*chosen, "(brickband_exit.btn {ui push_screen brickband_exit_screen})");
  Append(file, "{new BandScreen brickband_exit_screen (panels dialog_panel) (focus dialog_panel)"
               " (helpbar ((confirm helpbar_confirm)))"
               " (enter {dialog_panel set_yesno {localize brickband_exit_sure} no.btn}"
               "  {dialog_panel set_focus {dialog_panel find no.btn}})"
               " (exit)"
               " (SELECT_MSG {switch $component (yes.btn {exit}) (no.btn {ui pop_screen})})}");
  return true;
}

// The save keeps a language of its own, which won over the launcher's: a save made in English stayed in English. Once a
// session, in the main menu, the game's own change of language to the launcher's; Options > Language still changes it
// until the game closes.
bool ChangeLanguage(Node& file) {
  const char *name = nullptr, *other = nullptr;  // `other`: the American version, which the console's options never set
  switch (rex::cvar::Query<int32_t>("user_language")) {
    case 1: name = "eng", other = "usa"; break;
    case 3: name = "deu"; break;
    case 4: name = "fre", other = "usf"; break;
    case 5: name = "esp", other = "use"; break;
    case 6: name = "ita"; break;
    default: return true;
  }
  Node* panel = Object(file, "main_menu_artwork");
  Node* poll = Entry(panel, "poll");
  if (!poll) return false;
  std::string same = std::string("{== {profile_mgr get_language} ") + name + "}";
  if (other) same = "{|| " + same + " {== {profile_mgr get_language} " + other + "}}";
  Append(*poll, "{if {&& {! [brickband_language_set]} {! {ui in_transition}} {== {ui current_screen} main_screen}}"
                " {do {set [brickband_language_set] TRUE}"
                " {unless " + same + " {ui goto_screen loading_language_" + name + "_screen}}}}");
  Append(*panel, "(brickband_language_set FALSE)");
  return true;
}

// For the tools: quickplay on any stage, whatever the save has unlocked (the pipeline list, docs/native-x-renderer.md).
bool ChangeStage(Node& file, const std::string& stage) {
  Node* panel = Object(file, "quickplay_venuepanel");
  Node* set = Entry(panel, "set_venue");
  if (!set) return false;
  Append(*set, "{tour set_qp_venue {symbol \"" + stage + "\"}}");
  return true;
}

struct Language {
  const char* file;
  const char* exit;  // in capitals, as the menus' rows
  const char* sure;
};
// In the files' encoding, Latin-1.
constexpr Language kLanguages[] = {
    {"ui/eng/gen", "EXIT GAME", "Are you sure you want to exit the game?"},
    {"fusion/ui/locale/eng/gen", "EXIT GAME", "Are you sure you want to exit the game?"},
    {"fusion/ui/locale/usa/gen", "EXIT GAME", "Are you sure you want to exit the game?"},
    {"fusion/ui/locale/esp/gen", "SALIR DEL JUEGO", "\xBFSeguro que quieres salir del juego?"},
    {"fusion/ui/locale/use/gen", "SALIR DEL JUEGO", "\xBFSeguro que quieres salir del juego?"},
    {"fusion/ui/locale/fre/gen", "QUITTER LE JEU", "Voulez-vous vraiment quitter le jeu ?"},
    {"fusion/ui/locale/usf/gen", "QUITTER LE JEU", "Voulez-vous vraiment quitter le jeu ?"},
    {"fusion/ui/locale/deu/gen", "SPIEL BEENDEN", "M\xF6" "chtest du das Spiel wirklich beenden?"},
    {"fusion/ui/locale/ita/gen", "ESCI DAL GIOCO", "Vuoi davvero uscire dal gioco?"},
    {"fusion/ui/locale/dan/gen", "AFSLUT SPILLET", "Er du sikker p\xE5, at du vil afslutte spillet?"},
};

std::optional<std::vector<uint8_t>> Changed(const std::filesystem::path& root, const std::string& path,
                                            const std::function<bool(Node&)>& change) {
  std::vector<uint8_t> data;
  if (!lrb::ReadArkFile(root, path, data) || data.size() < 5) return std::nullopt;
  const std::vector<uint8_t> plain = lrb::ArkCipher(data);
  Parser parser(plain);
  Node file;
  file.type = kArray;
  if (parser.Byte() != 1 || !parser.Array(file) || !parser.AtEnd() || !change(file)) {
    REXLOG_WARN("[menus] {} is not as expected: no exit option", path);
    return std::nullopt;
  }
  std::vector<uint8_t> out{data[0], data[1], data[2], data[3], 1};  // the same key, before what it encrypts
  Write(out, file);
  const std::vector<uint8_t> coded = lrb::ArkCipher(out);
  std::copy(coded.begin(), coded.end(), out.begin() + 4);
  return out;
}

bool WriteWhole(const std::filesystem::path& path, const std::vector<uint8_t>& data) {
  std::ofstream out(path, std::ios::binary | std::ios::trunc);
  out.write(reinterpret_cast<const char*>(data.data()), std::streamsize(data.size()));
  return bool(out);
}

// --- The game's state ---

constexpr uint32_t kTheUI = 0x827A3698;  // the UI manager (its handler sub_823E88C0)
constexpr uint32_t kTransitionState = kTheUI + 40;
constexpr uint32_t kPushedScreens = kTheUI + 48;  // a list whose sentinel is itself while empty
constexpr uint32_t kCurrentScreen = kTheUI + 64;
constexpr uint32_t kObjectName = 24;

std::function<void()> g_exit;
std::vector<std::string> g_changed;  // the changed files

const uint8_t* GuestBase() {
  auto* kernel = rex::system::kernel_state();
  return kernel && kernel->memory() ? kernel->memory()->virtual_membase() : nullptr;
}

uint32_t Load32(const uint8_t* base, uint32_t address) {
  uint32_t value;
  std::memcpy(&value, base + address, sizeof(value));
  return __builtin_bswap32(value);
}

// The current screen's name, empty without one.
std::string_view ScreenName(const uint8_t* base) {
  const uint32_t screen = Load32(base, kCurrentScreen);
  if (screen < 0x40000000 || screen >= 0xC0000000) return {};
  const uint32_t name = Load32(base, screen + kObjectName);
  if (name < 0x40000000 || name >= 0xC0000000) return {};
  const char* text = reinterpret_cast<const char*>(base + name);
  return std::string_view(text, strnlen(text, 64));
}

bool OnTitleScreen() {
  const uint8_t* base = GuestBase();
  if (!base || Load32(base, kTransitionState) != 0 || Load32(base, kPushedScreens) != kPushedScreens) return false;
  const std::string_view name = ScreenName(base);
  return name == "main_startscreen" || name == "splash_screen";
}

}  // namespace

namespace lrb {

std::string CurrentScreen() {
  const uint8_t* base = GuestBase();
  return base && Load32(base, kTransitionState) == 0 ? std::string(ScreenName(base)) : std::string();
}

void AddExitOption(const std::filesystem::path& game_data_root, const std::filesystem::path& cache_root) {
  if (!REXCVAR_GET(lrb_exit_option)) return;
  std::vector<ArkChange> changes;
  auto change = [&](const std::string& path, const std::function<bool(Node&)>& how) {
    std::optional<std::vector<uint8_t>> data = Changed(game_data_root, path, how);
    if (data) changes.push_back({path, std::move(*data)});
    return data.has_value();
  };
  for (const Language& language : kLanguages) {
    if (!change(std::string(language.file) + "/locale.dtb", [&](Node& file) {
          Append(file, std::string("(brickband_exit \"") + language.exit + "\") (brickband_exit_sure \"" + language.sure + "\")");
          return true;
        })) {
      return;
    }
  }
  if (!change("fusion/ui/gen/pause.dtb", ChangePause)) return;
  if (!change("fusion/ui/main/gen/main_menu.dtb", [](Node& file) { return ChangeMain(file) && ChangeLanguage(file); })) {
    return;
  }

  if (const std::string stage = REXCVAR_GET(lrb_test_stage); !stage.empty() &&
      !change("fusion/ui/garage/gen/garage_venuepanel.dtb", [&](Node& file) { return ChangeStage(file, stage); })) {
    return;
  }

  const std::filesystem::path overlay = cache_root / "menus";
  std::error_code ec;
  std::filesystem::create_directories(overlay / "gen", ec);
  std::vector<uint8_t> table, archive;
  if (!ChangeArkTable(game_data_root, "gen/main_xbox_3.ark", changes, table, archive) ||
      !WriteWhole(overlay / "gen" / "main_xbox_3.ark", archive) || !WriteWhole(overlay / "gen" / "main_xbox.hdr", table)) {
    REXLOG_WARN("[menus] the changed menus were not written: no exit option");
    return;
  }
  const std::u8string path = overlay.u8string();
  std::string overlays = rex::cvar::Query<std::string>("game_data_overlays");
  overlays = std::string(path.begin(), path.end()) + (overlays.empty() ? "" : "|" + overlays);
  rex::cvar::SetFlagByName("game_data_overlays", overlays);
  for (const ArkChange& changed : changes) g_changed.push_back(changed.path);
  REXLOG_INFO("[menus] \"Exit game\" added to the pause and main menus ({} files changed)", changes.size());
}

void InitializeGameMenus(std::function<void()> exit) {
  g_exit = std::move(exit);
  rex::ui::SetQuitPromptCondition(OnTitleScreen);
}

bool StageShown() {
  const uint8_t* base = GuestBase();
  if (!base) return false;
  // test_game_screen in quickplay; the pause menu's art is 16:9 like the others'. Not the score, coop_endgame_screen.
  const std::string_view name = ScreenName(base);
  return name.ends_with("game_screen") && !name.ends_with("endgame_screen");
}

bool SongIsOver() {
  const uint8_t* base = GuestBase();
  if (!base) return false;
  // The screens of fusion/ui/endgame.
  const std::string_view name = ScreenName(base);
  for (std::string_view part : {"endgame", "complete", "lose", "itemunlocked", "nextstats", "special_event"}) {
    if (name.find(part) != std::string_view::npos) return true;
  }
  return false;
}

}  // namespace lrb

// {exit} in a script: the window closes, as with its button, and the launcher comes back.
REX_HOOK_RAW(sub_82306428) {
  const uint32_t result = ctx.r3.u32;
  std::memset(base + result, 0, 8);  // the script goes on with a 0
  REXLOG_INFO("[menus] the player leaves the game");
  if (g_exit) g_exit();
}

REX_EXTERN(__imp__sub_8221C410);

// Whether a script read is the one the executable knows: r3 its record (+0 the SHA-1 known, +4 its name), r4 the SHA-1 of
// what was read.
REX_HOOK_RAW(sub_8221C410) {
  const char* name = reinterpret_cast<const char*>(base + Load32(base, ctx.r3.u32 + 4));
  if (name[0] == '.' && name[1] == '/') name += 2;
  for (const std::string& changed : g_changed) {
    if (std::strncmp(name, changed.c_str(), changed.size() + 1) == 0) {
      ctx.r3.u64 = 1;
      return;
    }
  }
  __imp__sub_8221C410(ctx, base);
}
