// The home page (LRBRecomp): the art in full, the game's name on a brick at the top left, and under it the main menu as
// the game's own, a column of capitals with the chosen line in yellow between a pointer and a bar of studs. At the bottom
// a slim strip of the state: the last session, the achievements, the screen and frame rate.

#include <algorithm>
#include <array>
#include <cstdio>
#include <string>
#include <vector>

#include "app.h"

namespace launcher {

using namespace ui;

namespace {

std::string SizeText(Size size) { return std::to_string(size.first) + " × " + std::to_string(size.second); }

}  // namespace

void App::PlayPage(const ImRect& rect) {
  const Options& o = settings_.o;

  const float left = rect.Min.x + Px(64.0f);
  const float strip_height = Px(44.0f);
  const float strip_y = rect.Max.y - Px(22.0f) - strip_height;

  // A notice at the right, over the strip's line: the game closed with an error, the saves were copied, the launcher was just updated.
  ImRect notice(ImVec2(rect.Max.x - Px(56.0f) - Px(620.0f), strip_y - Px(66.0f)), ImVec2(rect.Max.x - Px(56.0f), strip_y - Px(14.0f)));
  if (game_exit_code_ != 0) {
    // A crash's code (0xC0000005) in hexadecimal, a small one as it is.
    char code[16];
    std::snprintf(code, sizeof(code), game_exit_code_ < 0x10000 ? "%u" : "0x%08X", game_exit_code_);
    char text[256];
    std::snprintf(text, sizeof(text), t_.game_closed_error, code);
    Notice(notice, true, text, t_.open_logs, Page::kCount);
  } else if (!profile_notice_.empty()) {
    Notice(notice, profile_notice_error_, profile_notice_.c_str(), nullptr, Page::kCount);
  } else if (!updated_from_.empty()) {
    char text[128];
    std::snprintf(text, sizeof(text), t_.updated_to, kVersion);
    Notice(notice, false, text, t_.see_whats_new, Page::kUpdates);
  }

  // The name: BRICK on a yellow brick, BAND large beside it, and the line under them.
  const float name_y = rect.Min.y + Px(14.0f);
  constexpr Type kMaker{Font::kDisplayBold, 44, 0.02f};
  constexpr Type kName{Font::kDisplayBold, 76, -0.01f};
  const float maker_width = MeasureText(kMaker, "BRICK").x + Px(36.0f);
  ImRect maker(ImVec2(left, name_y + Px(10.0f)), ImVec2(left + maker_width, name_y + Px(68.0f)));
  DrawBrick(maker, col::kAccent, 5, 9.0f);
  DrawLabel(kMaker, ImVec2(maker.Min.x + Px(18.0f), maker.Min.y), col::kOnAccent, "BRICK", maker.GetHeight() - Px(3.0f));
  DrawLabel(kName, ImVec2(maker.Max.x + Px(18.0f), maker.Min.y), col::kText, "BAND", maker.GetHeight() - Px(3.0f));
  constexpr Type kTagline{Font::kMedium, 16};
  DrawLabel(kTagline, ImVec2(left, maker.Max.y + Px(12.0f)), col::kTextMuted, t_.tagline);

  // The menu: Play first (the window's first focus: Enter or A plays at once), the other tabs, Quit.
  {
    struct Entry {
      const char* label;
      Page opens;  // kPlay: starts the game; kCount: quits
    };
    std::vector<Entry> entries = {{t_.nav_play, Page::kPlay}};
    if (game::kHasDlcPage) entries.push_back({t_.nav_dlc, Page::kDlc});
    entries.push_back({t_.nav_achievements, Page::kAchievements});
    entries.push_back({t_.nav_mods, Page::kModsHighway});
    entries.push_back({t_.nav_controls, Page::kControls});
    entries.push_back({t_.nav_settings, Page::kDisplay});
    entries.push_back({t_.quit, Page::kCount});
    const float top = maker.Max.y + Px(52.0f);
    const float room = strip_y - Px(20.0f) - top;
    const float step = std::min(Px(56.0f), room / float(entries.size()));
    const Type kLine{Font::kDisplayBold, std::min(40.0f, step / Px(1.0f) * 0.74f), 0.02f};
    const float text_x = left + Px(44.0f);
    const float bar_right = left + Px(430.0f);
    static size_t chosen = 0;
    chosen = std::min(chosen, entries.size() - 1);
    std::vector<std::array<ImGuiID, 2>> ids;
    std::vector<ImRect> lines;
    size_t next = chosen;
    for (size_t i = 0; i < entries.size(); ++i) {
      ImRect line(ImVec2(left, top + step * float(i)), ImVec2(bar_right, top + step * float(i + 1)));
      ImGui::PushID(int(i));
      ItemState state = Item("##menu", line);
      ImGui::PopID();
      const ImGuiID id = ImGui::GetItemID();
      ids.push_back({id, id});
      lines.push_back(line);
      if (i == 0) {
        ImGui::SetItemDefaultFocus();
        page_focus_ = id;
      }
      if (state.focused || (state.hovered && !ImGui::GetCurrentContext()->NavCursorVisible)) next = i;
      // Enter while the mouse chose the line (no focus shown): that line, not Play (App::Frame's default).
      const bool enter = i == chosen && i > 0 && !ImGui::GetCurrentContext()->NavCursorVisible && !confirm_.open &&
                         !ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId) &&
                         (ImGui::IsKeyPressed(ImGuiKey_Enter, false) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter, false));
      if (state.pressed || enter) {
        if (entries[i].opens == Page::kPlay) {
          result_ = Result::kPlay;
        } else if (entries[i].opens == Page::kCount) {
          AskQuit();
        } else {
          Navigate(entries[i].opens, PressedByNav());
        }
      }
    }
    chosen = next;
    home_on_play_ = chosen == 0;
    ColumnNav(ids);
    for (size_t i = 0; i < entries.size(); ++i) {
      const std::string label = Upper(entries[i].label);
      const bool on = i == chosen;
      const ImRect text(ImVec2(text_x, lines[i].Min.y), ImVec2(text_x + MeasureText(kLine, label).x, lines[i].Max.y));
      if (on) DrawSelection(text, bar_right);
      DrawLabel(kLine, ImVec2(text.Min.x + Px(2.0f), text.Min.y + Px(2.0f)), Fade(IM_COL32_BLACK, 0.7f), label, text.GetHeight());
      DrawLabel(kLine, text.Min, on ? col::kAccent : col::kText, label, text.GetHeight());
    }
  }

  // The strip: the panel over the art, its parts separated by hairlines.
  struct Part {
    Icon icon;
    ImU32 icon_color;
    std::string text;
    Page opens;  // kCount: none
  };
  std::vector<Part> parts;
  {
    std::string session = t_.no_session;
    for (const ProfileGame& game : profile_games_) {
      if (game.current && game.playtime.last) {
        char text[160];
        std::snprintf(text, sizeof(text), t_.last_session, WhenText(game.playtime.last).c_str(),
                      HoursText(game.playtime.seconds).c_str());
        session = text;
      }
    }
    parts.push_back({Icon::kClock, col::kTextDim, session, Page::kCount});
  }
  if (achievements_ && !achievements_->items.empty()) {
    char text[96];
    std::snprintf(text, sizeof(text), t_.strip_achievements, achievements_->unlocked, int(achievements_->items.size()));
    parts.push_back({Icon::kTrophy, col::kTextDim, text, Page::kAchievements});
  }
  {
    std::string screen = SizeText(settings_.OutputSize());
    if (*game::kFrameRateCvar) {
      for (const game::FrameRate& rate : game::kFrameRates) {
        if (rate.value == o.frame_rate) {
          screen += " \xC2\xB7 " + (rate.fps == 0 ? std::string(t_.framerate_unlimited) : std::to_string(rate.fps) + " FPS");
        }
      }
    }
    parts.push_back({Icon::kSliders, col::kTextDim, screen, Page::kDisplay});
  }
  // Launcher 3.30 (Gustavo's "mods-galeria" mockup): a new version is a button of its own at the strip's right, to
  // Settings > Updates (Y too); none while the installed one is the latest.
  float right = rect.Max.x - Px(56.0f);  // the free end of the strip's line
  if (const Release* newer = update_url_.empty() ? nullptr : NewerRelease()) {
    std::string number = newer->tag.size() > 1 && (newer->tag[0] == 'v' || newer->tag[0] == 'V') ? newer->tag.substr(1)
                                                                                                  : newer->tag;
    char text[128];
    std::snprintf(text, sizeof(text), t_.play_update, number.c_str());
    constexpr Type kUpdate{Font::kSemiBold, 15};
    const float width = Px(16.0f) + Px(18.0f) + Px(10.0f) + MeasureText(kUpdate, text).x + Px(10.0f) + Px(16.0f) +
                        Px(16.0f);
    ImRect button(ImVec2(rect.Max.x - Px(56.0f) - width, strip_y), ImVec2(rect.Max.x - Px(56.0f), strip_y + strip_height));
    right = button.Min.x - Px(20.0f);
    ItemState state = Item("##update", button);
    FillRect(button, state.hovered ? Fade(col::kAccent, 0.16f) : Fade(col::kAccent, 0.08f), 12.0f);
    StrokeRect(button, Fade(col::kAccent, state.hovered ? 0.9f : 0.6f), 12.0f);
    DrawIcon(Icon::kRefresh, ImVec2(button.Min.x + Px(16.0f), button.GetCenter().y - Px(9.0f)), 18.0f, col::kAccent, 2.0f);
    DrawLabel(kUpdate, ImVec2(button.Min.x + Px(16.0f) + Px(18.0f) + Px(10.0f), button.Min.y), col::kText, text,
              button.GetHeight());
    DrawIcon(Icon::kArrowRight, ImVec2(button.Max.x - Px(16.0f) - Px(16.0f), button.GetCenter().y - Px(8.0f)), 16.0f,
             col::kTextSoft, 2.0f);
    if (state.focused) FocusRing(button, 12.0f);
    const bool popup = ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId);
    if (state.pressed || (!popup && ButtonPressed(PadButton::kY))) Navigate(Page::kUpdates, true);
  }
  constexpr Type kPart{Font::kMedium, 15};
  float strip_width = Px(8.0f);
  for (const Part& part : parts) strip_width += Px(32.0f) + Px(18.0f) + Px(8.0f) + MeasureText(kPart, part.text).x;
  ImRect strip(ImVec2(left, strip_y), ImVec2(left + strip_width, strip_y + strip_height));
  FillRect(strip, col::kPanel, 12.0f);
  StrokeRect(strip, col::kHairline, 12.0f);
  float x = strip.Min.x + Px(4.0f);
  for (size_t i = 0; i < parts.size(); ++i) {
    const Part& part = parts[i];
    float width = Px(32.0f) + Px(18.0f) + Px(8.0f) + MeasureText(kPart, part.text).x;
    ImRect r(ImVec2(x, strip.Min.y), ImVec2(x + width, strip.Max.y));
    ItemState state;
    if (part.opens != Page::kCount) {
      ImGui::PushID(int(i));
      state = Item("##part", r);
      ImGui::PopID();
      if (state.pressed) Navigate(part.opens, PressedByNav());
    }
    if (i > 0) {
      FillRect(ImRect(ImVec2(r.Min.x, r.Min.y + Px(13.0f)), ImVec2(r.Min.x + Snap(Px(1.0f)), r.Max.y - Px(13.0f))),
               col::kHairline);
    }
    DrawIcon(part.icon, ImVec2(r.Min.x + Px(16.0f), r.GetCenter().y - Px(9.0f)), 18.0f, part.icon_color, 1.75f);
    DrawLabel(kPart, ImVec2(r.Min.x + Px(16.0f) + Px(18.0f) + Px(8.0f), r.Min.y),
              state.hovered ? col::kText : col::kTextSoft, part.text, r.GetHeight());
    if (state.focused) {
      FocusRing(ImRect(ImVec2(r.Min.x + Px(4.0f), r.Min.y + Px(4.0f)), ImVec2(r.Max.x - Px(4.0f), r.Max.y - Px(4.0f))),
                8.0f);
    }
    x += width;
  }

  // Support for the author: small and grey at the right, brighter under the mouse.
  if (*game::kSupportPage) {
    constexpr Type kSupport{Font::kMedium, 14};
    const float width = Px(12.0f) + Px(16.0f) + Px(8.0f) + MeasureText(kSupport, t_.support).x + Px(12.0f);
    const ImRect r(ImVec2(right - width, strip_y + Px(6.0f)), ImVec2(right, strip_y + strip_height - Px(6.0f)));
    const ItemState state = Item("##support", r);
    const bool lit = state.hovered || state.focused;
    FillRect(r, col::kPanel, 8.0f);
    StrokeRect(r, col::kHairline, 8.0f);
    DrawIcon(Icon::kHeart, ImVec2(r.Min.x + Px(12.0f), r.GetCenter().y - Px(8.0f)), 16.0f, lit ? col::kAccent : col::kTextDim, 1.75f);
    DrawLabel(kSupport, ImVec2(r.Min.x + Px(36.0f), r.Min.y), lit ? col::kText : col::kTextMuted, t_.support, r.GetHeight());
    if (state.focused) FocusRing(r, 8.0f);
    if (state.pressed) OpenUrl(game::kSupportPage);
  }
}

void App::Notice(const ImRect& rect, bool error, const char* text, const char* link, Page link_page) {
  ImU32 color = error ? col::kError : col::kSuccess;
  FillRect(rect, error ? col::kErrorTint : col::kNoticeTint, 10.0f);
  StrokeRect(rect, Fade(color, 0.55f), 10.0f);
  ImVec2 icon(rect.Min.x + Px(16.0f), rect.Min.y + (rect.GetHeight() - Px(20.0f)) * 0.5f);
  DrawIcon(error ? Icon::kAlert : Icon::kCheck, icon, 20.0f, color, 2.0f);
  constexpr Type kText{Font::kMedium, 14};
  float x = rect.Min.x + Px(48.0f);
  DrawLabel(kText, ImVec2(x, rect.Min.y), col::kText, text, rect.GetHeight());
  constexpr Type kLinkType{Font::kSemiBold, 14};
  if (!link || !*link) {
    return;
  }
  float link_width = MeasureText(kLinkType, link).x + Px(20.0f);
  float link_x = std::max(x + MeasureText(kText, text).x + Px(24.0f), rect.Max.x - Px(16.0f) - link_width);
  if (Link("notice", ImVec2(link_x, rect.Min.y + (rect.GetHeight() - LineHeight(kLinkType)) * 0.5f), link)) {
    if (link_page == Page::kCount) {
      OpenFolder(exe_dir_ / L"logs");
    } else {
      Navigate(link_page, false);
    }
  }
}

}  // namespace launcher
