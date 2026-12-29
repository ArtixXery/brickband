// This game's own texts (game.h), in the launcher's languages: the switches, the DLC page's line, and the guitar's and the
// drums' functions on the Controls page (Rock Band 2's, from RB2Recomp).

#include "game.h"

#include "settings.h"

namespace launcher::game {

const GameTexts& GameTextsFor(uint32_t language) {
  static const GameTexts kEnglish{
      .toggles = {"Film frame rate", "Some looks show the band at only 30 FPS (off: at your frame rate)."},
      .toggle_help = {"Some looks show the stage as a film does: its picture changes some 30 times a second while the note highway stays smooth, as on the console. Off, the stage and the band move at your frame rate."},
      .dlc_where = "The game shows the songs beside the disc's in the song list. It only lists those rated for all ages.",
      .part_instrument = "Guitar",
      .part_vocals = "Vocals",
      .song_star = "Overdrive",
  };
  static const GameTexts kGerman{
      .toggles = {"Filmbildrate", "Manche Looks zeigen die Band mit nur 30 FPS (aus: mit deiner Bildrate)."},
      .toggle_help = {"Manche Looks zeigen die Bühne wie einen Film: Ihr Bild wechselt etwa 30-mal pro Sekunde, während das Notenbrett flüssig bleibt, wie auf der Konsole. Aus: Bühne und Band bewegen sich mit deiner Bildrate."},
      .dlc_where = "Das Spiel zeigt die Songs neben denen der Disc in der Songliste. Es zeigt nur die für alle Altersgruppen freigegebenen.",
      .part_instrument = "Gitarre",
      .part_vocals = "Gesang",
      .song_star = "Overdrive",
  };
  static const GameTexts kFrench{
      .toggles = {"Cadence de cinéma", "Certains styles affichent le groupe à 30 FPS seulement (désactivé : à votre fréquence)."},
      .toggle_help = {"Certains styles montrent la scène comme un film : son image change environ 30 fois par seconde alors que le manche reste fluide, comme sur la console. Désactivé, la scène et le groupe bougent à votre fréquence d'images."},
      .dlc_where = "Le jeu affiche les chansons à côté de celles du disque dans la liste. Il ne montre que celles classées tout public.",
      .part_instrument = "Guitare",
      .part_vocals = "Chant",
      .song_star = "Overdrive",
  };
  static const GameTexts kSpanish{
      .toggles = {"Cuadros de película", "Algunos estilos muestran a la banda a solo 30 FPS (desactivado: a tus FPS)."},
      .toggle_help = {"Algunos estilos muestran el escenario como una película: su imagen cambia unas 30 veces por segundo mientras el mástil de notas sigue fluido, como en la consola. Desactivado, el escenario y la banda se mueven a tus FPS."},
      .dlc_where = "El juego muestra las canciones junto a las del disco en la lista de canciones. Solo lista las aptas para todas las edades.",
      .part_instrument = "Guitarra",
      .part_vocals = "Voz",
      .song_star = "Overdrive",
  };
  static const GameTexts kItalian{
      .toggles = {"Cadenza da film", "Alcuni stili mostrano la band a soli 30 FPS (disattivato: ai tuoi FPS)."},
      .toggle_help = {"Alcuni stili mostrano il palco come un film: la sua immagine cambia circa 30 volte al secondo mentre la tastiera delle note resta fluida, come sulla console. Disattivato, il palco e la band si muovono ai tuoi FPS."},
      .dlc_where = "Il gioco mostra le canzoni accanto a quelle del disco nella lista. Elenca solo quelle adatte a tutte le età.",
      .part_instrument = "Chitarra",
      .part_vocals = "Voce",
      .song_star = "Overdrive",
  };
  switch (language) {
    case 3:
      return kGerman;
    case 4:
      return kFrench;
    case 5:
      return kSpanish;
    case 6:
      return kItalian;
    default:
      return kEnglish;
  }
}

namespace {

// The frets' colors (GH Warriors of Rock's) and the chips' text colors.
constexpr uint32_t kGreen = 0x3FAE5F;
constexpr uint32_t kRed = 0xD9443A;
constexpr uint32_t kYellow = 0xE8C547;
constexpr uint32_t kBlue = 0x3E82D6;
constexpr uint32_t kOrange = 0xEB8A35;
constexpr uint32_t kGrey = 0x2A2A30;
constexpr uint32_t kOnFret = 0x0E0E10;
constexpr uint32_t kOnGrey = 0xC9C9D0;
constexpr uint32_t kOnOverdrive = 0x8FD3F5;

// One language's words for the guitar's functions.
struct ControlWords {
  const char* frets;
  const char* strum_group;
  const char* menus;
  const char* green;
  const char* red;
  const char* yellow;
  const char* blue;
  const char* orange;
  const char* strum_up;
  const char* strum_down;
  const char* whammy;
  const char* whammy_chip;
  const char* dpad_up;
  const char* dpad_down;
  const char* right_stick;
};

// The game's guitar (and bass) on the Xbox 360 controller, as a Rock Band guitar sends it (what the game reads from a
// guitar, and from a controller or the keyboard reported as one, src/startup.cpp's gamepad_subtype): the frets on A,
// B, Y, X and LB, strumming on the D-pad, the whammy bar on the right stick, Overdrive on Back.
std::vector<GameControlGroup> Guitar(const ControlWords& w) {
  return {
      {w.frets,
       {
           {int(Bind::kA), "", kGreen, kOnFret, w.green},
           {int(Bind::kB), "", kRed, kOnFret, w.red},
           {int(Bind::kY), "", kYellow, kOnFret, w.yellow},
           {int(Bind::kX), "", kBlue, kOnFret, w.blue},
           {int(Bind::kLeftShoulder), "", kOrange, kOnFret, w.orange},
       }},
      {w.strum_group,
       {
           {int(Bind::kDpadUp), "\xE2\x86\x91", kGrey, kOnGrey, w.strum_up, w.dpad_up},
           {int(Bind::kDpadDown), "\xE2\x86\x93", kGrey, kOnGrey, w.strum_down, w.dpad_down},
           {int(Bind::kRStickRight), w.whammy_chip, kGrey, kOnGrey, w.whammy, w.right_stick},
           {int(Bind::kBack), "OD", kGrey, kOnOverdrive, "Overdrive"},
       }},
      {w.menus,
       {
           {int(Bind::kStart), "START", kGrey, kOnGrey, "Start"},
       }},
  };
}

// One language's words for the drums' functions.
struct DrumWords {
  const char* pads;
  const char* kick_group;
  const char* menus;
  const char* red;
  const char* yellow;
  const char* blue;
  const char* green;
  const char* kick;
  const char* kick_chip;
  const char* dpad_up;
  const char* dpad_down;
};

// The game's drums on the Xbox 360 controller, as a Rock Band kit sends them: the pads on B (red), Y (yellow), X
// (blue) and A (green), the kick pedal on LB, Overdrive on Back; the menus on the D-pad and Start. One kit: the same
// list for both lane settings (game.h's kHasFourLaneDrums is off).
std::vector<GameControlGroup> Drums(const DrumWords& w) {
  return {
      {w.pads,
       {
           {int(Bind::kB), "", kRed, kOnFret, w.red},
           {int(Bind::kY), "", kYellow, kOnFret, w.yellow},
           {int(Bind::kX), "", kBlue, kOnFret, w.blue},
           {int(Bind::kA), "", kGreen, kOnFret, w.green},
       }},
      {w.kick_group,
       {
           {int(Bind::kLeftShoulder), w.kick_chip, kGrey, kOnGrey, w.kick},
           {int(Bind::kBack), "OD", kGrey, kOnOverdrive, "Overdrive"},
       }},
      {w.menus,
       {
           {int(Bind::kDpadUp), "\xE2\x86\x91", kGrey, kOnGrey, w.dpad_up, w.dpad_up},
           {int(Bind::kDpadDown), "\xE2\x86\x93", kGrey, kOnGrey, w.dpad_down, w.dpad_down},
           {int(Bind::kStart), "START", kGrey, kOnGrey, "Start"},
       }},
  };
}

}  // namespace

const std::vector<GameControlGroup>& GameDrumControlsFor(uint32_t language, bool) {
  static const std::vector<GameControlGroup> kEnglish = Drums({
      "Drums \xC2\xB7 Pads", "Drums \xC2\xB7 Kick and Overdrive", "Menus", "Red pad", "Yellow pad", "Blue pad",
      "Green pad", "Kick pedal", "KICK", "D-pad up", "D-pad down"});
  static const std::vector<GameControlGroup> kGerman = Drums({
      "Schlagzeug \xC2\xB7 Pads", "Schlagzeug \xC2\xB7 Bass und Overdrive", "Menüs", "Rotes Pad", "Gelbes Pad",
      "Blaues Pad", "Grünes Pad", "Bassdrum-Pedal", "BASS", "Steuerkreuz hoch", "Steuerkreuz runter"});
  static const std::vector<GameControlGroup> kFrench = Drums({
      "Batterie \xC2\xB7 Pads", "Batterie \xC2\xB7 Grosse caisse et Overdrive", "Menus", "Pad rouge", "Pad jaune",
      "Pad bleu", "Pad vert", "Pédale de grosse caisse", "GC", "Croix haut", "Croix bas"});
  static const std::vector<GameControlGroup> kSpanish = Drums({
      "Batería \xC2\xB7 Pads", "Batería \xC2\xB7 Bombo y Overdrive", "Menús", "Pad rojo", "Pad amarillo",
      "Pad azul", "Pad verde", "Pedal del bombo", "BOMBO", "Cruceta arriba", "Cruceta abajo"});
  static const std::vector<GameControlGroup> kItalian = Drums({
      "Batteria \xC2\xB7 Pad", "Batteria \xC2\xB7 Cassa e Overdrive", "Menu", "Pad rosso", "Pad giallo", "Pad blu",
      "Pad verde", "Pedale della cassa", "CASSA", "Croce su", "Croce giù"});
  switch (language) {
    case 3:
      return kGerman;
    case 4:
      return kFrench;
    case 5:
      return kSpanish;
    case 6:
      return kItalian;
    default:
      return kEnglish;
  }
}

const std::vector<GameControlGroup>& GameControlsFor(uint32_t language) {
  static const std::vector<GameControlGroup> kEnglish = Guitar({
      "Guitar \xC2\xB7 Frets", "Guitar \xC2\xB7 Strum and effects", "Menus", "Green fret", "Red fret", "Yellow fret",
      "Blue fret", "Orange fret", "Strum up", "Strum down", "Whammy bar", "WHAM", "D-pad up", "D-pad down",
      "Right stick"});
  static const std::vector<GameControlGroup> kGerman = Guitar({
      "Gitarre \xC2\xB7 Bünde", "Gitarre \xC2\xB7 Anschlag und Effekte", "Menüs", "Grüner Bund", "Roter Bund",
      "Gelber Bund", "Blauer Bund", "Oranger Bund", "Anschlag hoch", "Anschlag runter", "Whammy-Hebel", "WHAM",
      "Steuerkreuz hoch", "Steuerkreuz runter", "Rechter Stick"});
  static const std::vector<GameControlGroup> kFrench = Guitar({
      "Guitare \xC2\xB7 Frettes", "Guitare \xC2\xB7 Grattage et effets", "Menus", "Frette verte", "Frette rouge",
      "Frette jaune", "Frette bleue", "Frette orange", "Grattage haut", "Grattage bas", "Levier de vibrato", "VIBR",
      "Croix haut", "Croix bas", "Stick droit"});
  static const std::vector<GameControlGroup> kSpanish = Guitar({
      "Guitarra \xC2\xB7 Trastes", "Guitarra \xC2\xB7 Rasgueo y efectos", "Menús", "Traste verde", "Traste rojo",
      "Traste amarillo", "Traste azul", "Traste naranja", "Rasgueo arriba", "Rasgueo abajo", "Palanca de trémolo",
      "TRÉM", "Cruceta arriba", "Cruceta abajo", "Stick derecho"});
  static const std::vector<GameControlGroup> kItalian = Guitar({
      "Chitarra \xC2\xB7 Tasti", "Chitarra \xC2\xB7 Plettro ed effetti", "Menu", "Tasto verde", "Tasto rosso",
      "Tasto giallo", "Tasto blu", "Tasto arancione", "Plettrata su", "Plettrata giù", "Leva del vibrato", "VIBR",
      "Croce su", "Croce giù", "Levetta destra"});
  switch (language) {
    case 3:
      return kGerman;
    case 4:
      return kFrench;
    case 5:
      return kSpanish;
    case 6:
      return kItalian;
    default:
      return kEnglish;
  }
}

}  // namespace launcher::game
