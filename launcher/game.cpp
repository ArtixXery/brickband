// This game's own texts (game.h), in the launcher's languages: the switches, the DLC page's line, and the guitar's and the
// drums' functions on the Controls page (Rock Band 2's, from RB2Recomp).

#include "game.h"

#include "settings.h"

namespace launcher::game {

const GameTexts& GameTextsFor(uint32_t language) {
  static const GameTexts kEnglish{
      .toggles = {"Film grain", "The grain over the image during a song.", "Bloom", "The glow around lights and bright surfaces.", "Color looks", "The venues' black and white, sepia, negative and tinted looks.", "Trails", "Ghost images left behind what moves, in some looks.", "Film frame rate", "Some looks show the band at only 30 FPS (off: at your frame rate).", "Depth of field", "The background blurred in some camera shots.", "Texture packs", "Draws the images of the textures folder, beside the game, over its own."},
      .toggle_help = {"A fine grain over the image, as in a film or an old video. Off, the picture is clean.", "The halo around the stage's lights and the brightest surfaces. Off, the image is crisper and flatter.", "The looks a venue changes between during a song: black and white, sepia, negative, posterized colors, tints. Off, the scene keeps its own colors; so does the image while the band is failing.", "Some looks leave fading copies behind what moves, as an old video camera. Off, there are none.", "Some looks show the stage as a film does: its picture changes some 30 times a second while the note highway stays smooth, as on the console. Off, the stage and the band move at your frame rate.", "Blurs the background in some shots, as a camera's lens does. Off, everything is sharp.", "Put images named by a texture's hash (.png, .jpg, .tga) in the textures folder beside the game, and they are drawn in place of the game's, at any size. With NativeXRenderer only. No pack comes with this project."},
      .choices = {"Depth of field strength", "How much the background is blurred.", "FPS counter", "The frame rate over the game.", "Counter's place", "The corner it is shown in."},
      .choice_help = {"How much the camera shots blur what is out of focus. 100 % is the console's.", "Shows the game's own frame rate over it. Detailed adds the time of a frame, the slowest 1 % of them and a graph.", "The corner of the screen the frame rate is shown in."},
      .choice_values = {{{}, {"Off", "FPS", "Detailed"}, {"Top left", "Top right", "Bottom left", "Bottom right"}}},
      .dlc_where = "The game shows the songs beside the disc's in the song list. It only lists those rated for all ages.",
      .part_instrument = "Guitar",
      .part_vocals = "Vocals",
      .gh3_layout_tip = "Play style (each controller its own): Controller, as in Guitar Hero III: in a song a fret pressed plays its note, with no strum. The frets are LT, LB, RB, RT and A, Overdrive is Back or the D-pad, the whammy bar either stick. Guitar: as an Xbox 360 guitar, strumming on the D-pad.",
      .gh3_keyboard_tip = "Play style: Controller, as in Guitar Hero III: in a song pressing a fret's key plays its note, with no strum. Guitar: the arrows strum.",
      .song_star = "Overdrive",
  };
  static const GameTexts kGerman{
      .toggles = {"Filmkorn", "Das Korn über dem Bild während eines Songs.", "Bloom", "Das Leuchten um Lichter und helle Flächen.", "Farblooks", "Die Looks der Bühnen: Schwarzweiß, Sepia, Negativ und Tönungen.", "Schlieren", "Geisterbilder hinter Bewegtem, in manchen Looks.", "Filmbildrate", "Manche Looks zeigen die Band mit nur 30 FPS (aus: mit deiner Bildrate).", "Tiefenschärfe", "Der unscharfe Hintergrund in manchen Kameraeinstellungen.", "Texturpakete", "Zeigt die Bilder des Ordners textures neben dem Spiel statt der eigenen."},
      .toggle_help = {"Ein feines Korn über dem Bild, wie in einem Film oder alten Video. Aus: das Bild ist sauber.", "Der Lichthof um Bühnenlichter und die hellsten Flächen. Aus: das Bild ist schärfer und flacher.", "Die Looks, zwischen denen eine Bühne im Song wechselt: Schwarzweiß, Sepia, Negativ, Tönungen. Aus: die Szene behält ihre Farben, auch wenn die Band versagt.", "Manche Looks hinterlassen verblassende Kopien, wie eine alte Videokamera. Aus: keine.", "Manche Looks zeigen die Bühne wie einen Film: Ihr Bild wechselt etwa 30-mal pro Sekunde, während das Notenbrett flüssig bleibt, wie auf der Konsole. Aus: Bühne und Band bewegen sich mit deiner Bildrate.", "Zeichnet in manchen Einstellungen den Hintergrund unscharf, wie ein Kameraobjektiv. Aus: alles ist scharf.", "Lege Bilder mit dem Hash einer Textur als Namen (.png, .jpg, .tga) in den Ordner textures neben dem Spiel: Sie werden statt der Texturen des Spiels gezeichnet, in jeder Größe. Nur mit NativeXRenderer. Dieses Projekt bringt kein Paket mit."},
      .choices = {"Stärke der Tiefenschärfe", "Wie unscharf der Hintergrund ist.", "FPS-Anzeige", "Die Bildrate über dem Spiel.", "Platz der Anzeige", "Die Ecke, in der sie steht."},
      .choice_help = {"Wie stark die Kamera zeichnet, was nicht im Fokus ist. 100 % ist wie auf der Konsole.", "Zeigt die Bildrate des Spiels. Ausführlich ergänzt die Zeit eines Bildes, das langsamste 1 % und einen Verlauf.", "Die Bildschirmecke, in der die Bildrate steht."},
      .choice_values = {{{}, {"Aus", "FPS", "Ausführlich"}, {"Oben links", "Oben rechts", "Unten links", "Unten rechts"}}},
      .dlc_where = "Das Spiel zeigt die Songs neben denen der Disc in der Songliste. Es zeigt nur die für alle Altersgruppen freigegebenen.",
      .part_instrument = "Gitarre",
      .part_vocals = "Gesang",
      .gh3_layout_tip = "Spielstil (je Controller): Controller, wie in Guitar Hero III: Im Song spielt ein gedrückter Bund seine Note, ohne Anschlag. Die Bünde sind LT, LB, RB, RT und A, Overdrive ist Back oder das Steuerkreuz, der Whammy-Hebel ein Stick. Gitarre: wie eine Xbox-360-Gitarre, Anschlag auf dem Steuerkreuz.",
      .gh3_keyboard_tip = "Spielstil: Controller, wie in Guitar Hero III: Im Song spielt die Taste eines Bunds seine Note, ohne Anschlag. Gitarre: die Pfeile schlagen an.",
      .song_star = "Overdrive",
  };
  static const GameTexts kFrench{
      .toggles = {"Grain de film", "Le grain sur l'image pendant une chanson.", "Bloom", "Le halo autour des lumières et des surfaces claires.", "Styles de couleur", "Les styles des scènes : noir et blanc, sépia, négatif et teintes.", "Traînées", "Des images fantômes derrière ce qui bouge, dans certains styles.", "Cadence de cinéma", "Certains styles affichent le groupe à 30 FPS seulement (désactivé : à votre fréquence).", "Profondeur de champ", "L'arrière-plan flou dans certains plans.", "Packs de textures", "Affiche les images du dossier textures, à côté du jeu, à la place des siennes."},
      .toggle_help = {"Un grain fin sur l'image, comme dans un film ou une vieille vidéo. Désactivé, l'image est nette.", "Le halo autour des lumières de la scène et des surfaces les plus claires. Désactivé, l'image est plus nette et plus plate.", "Les styles qu'une scène prend pendant une chanson : noir et blanc, sépia, négatif, teintes. Désactivé, la scène garde ses couleurs, même quand le groupe échoue.", "Certains styles laissent des copies qui s'effacent, comme une vieille caméra. Désactivé, il n'y en a pas.", "Certains styles montrent la scène comme un film : son image change environ 30 fois par seconde alors que le manche reste fluide, comme sur la console. Désactivé, la scène et le groupe bougent à votre fréquence d'images.", "Floute l'arrière-plan dans certains plans, comme un objectif. Désactivé, tout est net.", "Mettez des images nommées par l'empreinte d'une texture (.png, .jpg, .tga) dans le dossier textures à côté du jeu : elles remplacent celles du jeu, à n'importe quelle taille. Avec NativeXRenderer seulement. Aucun pack n'est fourni."},
      .choices = {"Force de la profondeur de champ", "À quel point l'arrière-plan est flou.", "Compteur de FPS", "La fréquence d'images par-dessus le jeu.", "Place du compteur", "Le coin où il s'affiche."},
      .choice_help = {"À quel point les plans floutent ce qui n'est pas net. 100 % : comme sur la console.", "Affiche la fréquence du jeu. Détaillé ajoute la durée d'une image, le 1 % le plus lent et un graphique.", "Le coin de l'écran où s'affiche la fréquence."},
      .choice_values = {{{}, {"Désactivé", "FPS", "Détaillé"}, {"En haut à gauche", "En haut à droite", "En bas à gauche", "En bas à droite"}}},
      .dlc_where = "Le jeu affiche les chansons à côté de celles du disque dans la liste. Il ne montre que celles classées tout public.",
      .part_instrument = "Guitare",
      .part_vocals = "Chant",
      .gh3_layout_tip = "Style de jeu (propre à chaque manette) : Manette, comme dans Guitar Hero III : dans une chanson, une frette enfoncée joue sa note, sans gratter. Les frettes sont LT, LB, RB, RT et A, l'Overdrive est Back ou la croix, le vibrato un stick. Guitare : comme une guitare Xbox 360, on gratte avec la croix.",
      .gh3_keyboard_tip = "Style de jeu : Manette, comme dans Guitar Hero III : dans une chanson, la touche d'une frette joue sa note, sans gratter. Guitare : les flèches grattent.",
      .song_star = "Overdrive",
  };
  static const GameTexts kSpanish{
      .toggles = {"Grano de película", "El grano sobre la imagen durante una canción.", "Bloom", "El resplandor alrededor de las luces y las superficies brillantes.", "Estilos de color", "Los estilos en blanco y negro, sepia, negativo y con tintes de los escenarios.", "Estelas", "Imágenes fantasma detrás de lo que se mueve, en algunos estilos.", "Cuadros de película", "Algunos estilos muestran a la banda a solo 30 FPS (desactivado: a tus FPS).", "Profundidad de campo", "El fondo desenfocado en algunas tomas de cámara.", "Paquetes de texturas", "Dibuja las imágenes de la carpeta textures, junto al juego, en lugar de las suyas."},
      .toggle_help = {"Un grano fino sobre la imagen, como en una película o un video antiguo. Desactivado, la imagen queda limpia.", "El halo alrededor de las luces del escenario y las superficies más brillantes. Desactivado, la imagen es más nítida y más plana.", "Los estilos entre los que cambia un escenario durante una canción: blanco y negro, sepia, negativo, tintes. Desactivado, la escena conserva sus colores, también cuando la banda está fallando.", "Algunos estilos dejan copias que se desvanecen, como una cámara de video antigua. Desactivado, no hay estelas.", "Algunos estilos muestran el escenario como una película: su imagen cambia unas 30 veces por segundo mientras el mástil de notas sigue fluido, como en la consola. Desactivado, el escenario y la banda se mueven a tus FPS.", "Desenfoca el fondo en algunas tomas, como el lente de una cámara. Desactivado, todo queda nítido.", "Pon imágenes con el código (hash) de una textura como nombre (.png, .jpg, .tga) en la carpeta textures junto al juego y se dibujarán en lugar de las originales, a cualquier tamaño. Solo con NativeXRenderer. Este proyecto no incluye ningún paquete."},
      .choices = {"Intensidad del desenfoque", "Qué tanto se desenfoca el fondo.", "Contador de FPS", "Los cuadros por segundo sobre el juego.", "Lugar del contador", "La esquina donde se muestra."},
      .choice_help = {"Qué tanto desenfocan las tomas lo que queda fuera de foco. 100 % es como en la consola.", "Muestra los FPS reales del juego. Detallado agrega el tiempo de cada cuadro, el 1 % más lento y una gráfica.", "La esquina de la pantalla donde se muestran los FPS."},
      .choice_values = {{{}, {"Desactivado", "FPS", "Detallado"}, {"Arriba a la izquierda", "Arriba a la derecha", "Abajo a la izquierda", "Abajo a la derecha"}}},
      .dlc_where = "El juego muestra las canciones junto a las del disco en la lista de canciones. Solo lista las aptas para todas las edades.",
      .part_instrument = "Guitarra",
      .part_vocals = "Voz",
      .gh3_layout_tip = "Estilo de juego (cada control el suyo): Control, como en Guitar Hero III: en una canción, pulsar un traste toca su nota, sin rasguear. Los trastes son LT, LB, RB, RT y A; el Overdrive es Back o la cruceta, y la palanca cualquiera de los sticks. Guitarra: como una guitarra de Xbox 360, rasgueando con la cruceta.",
      .gh3_keyboard_tip = "Estilo de juego: Control, como en Guitar Hero III: en una canción, la tecla de un traste toca su nota, sin rasguear. Guitarra: las flechas rasguean.",
      .song_star = "Overdrive",
  };
  static const GameTexts kItalian{
      .toggles = {"Grana della pellicola", "La grana sull'immagine durante un brano.", "Bloom", "Il bagliore attorno a luci e superfici chiare.", "Stili di colore", "Gli stili dei palchi: bianco e nero, seppia, negativo e tinte.", "Scie", "Immagini fantasma dietro ciò che si muove, in alcuni stili.", "Cadenza da film", "Alcuni stili mostrano la band a soli 30 FPS (disattivato: ai tuoi FPS).", "Profondità di campo", "Lo sfondo sfocato in alcune inquadrature.", "Pacchetti di texture", "Mostra le immagini della cartella textures, accanto al gioco, al posto delle sue."},
      .toggle_help = {"Una grana fine sull'immagine, come in un film o un vecchio video. Disattivata, l'immagine è pulita.", "L'alone attorno alle luci del palco e alle superfici più chiare. Disattivato, l'immagine è più nitida e più piatta.", "Gli stili tra cui cambia un palco durante un brano: bianco e nero, seppia, negativo, tinte. Disattivati, la scena mantiene i suoi colori, anche quando la band sta fallendo.", "Alcuni stili lasciano copie che svaniscono, come una vecchia videocamera. Disattivate, non ce ne sono.", "Alcuni stili mostrano il palco come un film: la sua immagine cambia circa 30 volte al secondo mentre la tastiera delle note resta fluida, come sulla console. Disattivato, il palco e la band si muovono ai tuoi FPS.", "Sfoca lo sfondo in alcune inquadrature, come un obiettivo. Disattivata, tutto è nitido.", "Metti immagini con l'hash di una texture come nome (.png, .jpg, .tga) nella cartella textures accanto al gioco: vengono mostrate al posto di quelle del gioco, a qualsiasi dimensione. Solo con NativeXRenderer. Il progetto non include pacchetti."},
      .choices = {"Intensità della sfocatura", "Quanto è sfocato lo sfondo.", "Contatore FPS", "La frequenza dei fotogrammi sopra il gioco.", "Posizione del contatore", "L'angolo in cui si trova."},
      .choice_help = {"Quanto le inquadrature sfocano ciò che è fuori fuoco. 100 % è come sulla console.", "Mostra gli FPS del gioco. Dettagliato aggiunge il tempo di un fotogramma, l'1 % più lento e un grafico.", "L'angolo dello schermo in cui sono mostrati gli FPS."},
      .choice_values = {{{}, {"Disattivato", "FPS", "Dettagliato"}, {"In alto a sinistra", "In alto a destra", "In basso a sinistra", "In basso a destra"}}},
      .dlc_where = "Il gioco mostra le canzoni accanto a quelle del disco nella lista. Elenca solo quelle adatte a tutte le età.",
      .part_instrument = "Chitarra",
      .part_vocals = "Voce",
      .gh3_layout_tip = "Stile di gioco (di ogni controller): Controller, come in Guitar Hero III: in un brano un tasto premuto suona la sua nota, senza pennata. I tasti sono LT, LB, RB, RT e A, l'Overdrive è Back o la croce, la leva uno degli stick. Chitarra: come una chitarra Xbox 360, con la pennata sulla croce.",
      .gh3_keyboard_tip = "Stile di gioco: Controller, come in Guitar Hero III: in un brano il tasto di una nota la suona, senza pennata. Chitarra: le frecce danno la pennata.",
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
