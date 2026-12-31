<p align="center"><img src="docs/images/logo.png" width="420" alt="Brick Band"></p>

<p align="center">
  <a href="https://github.com/ArtixXery/brickband/releases/latest"><img alt="Descargar para Windows" src="https://img.shields.io/github/v/release/ArtixXery/brickband?style=for-the-badge&label=Descargar%20para%20Windows&color=d01012"></a>
  <a href="https://github.com/ArtixXery/brickband/releases"><img alt="Descargas" src="https://img.shields.io/github/downloads/ArtixXery/brickband/total?style=for-the-badge&label=Descargas&color=30363d"></a>
  <a href="https://recomplauncher.com/game/brickband"><img alt="Steam Deck: compatible" src="https://img.shields.io/badge/Steam%20Deck-Compatible-2EA44F?style=for-the-badge&logo=steamdeck&logoColor=white"></a>
  <a href="https://ko-fi.com/artix04"><img alt="Invítame un café en Ko-fi" src="https://img.shields.io/badge/Ko--fi-Inv%C3%ADtame%20un%20caf%C3%A9-FF5E5B?style=for-the-badge&logo=kofi&logoColor=white"></a>
</p>

<p align="center">
  <a href="https://recomplauncher.com/game/brickband"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Disponible en RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a>
</p>

<p align="center">
  <b>Juega LRB en tu PC, de forma nativa.</b><br>
  El juego musical de Xbox 360 de 2009, recompilado: sin emulador que configurar. Gráficos nítidos, pantallas anchas,<br>
  más cuadros por segundo, y tu guitarra, tu mando o tu teclado.
</p>

<p align="center"><a href="README.md">English</a> · Español</p>

<p align="center"><img src="docs/images/song-1.jpg" alt="Una canción en la estación de tren"></p>

> [!IMPORTANT]
> **Necesitas tu propia copia del juego.** Aquí no están ni estarán sus archivos ni su código.
> - Una copia de Xbox 360 que sea tuya, como imagen de disco (`.iso`) o como carpeta extraída con `default.xex`.
> - No pidas los archivos del juego, y no los compartas ni enlaces.
>
> Es un proyecto de fans no oficial, sin relación con los editores, desarrolladores o dueños de las marcas del juego, ni su respaldo.

**Brick Band** es este proyecto y su launcher. **LRB** es el nombre clave que se usa aquí para el juego original (title ID
`575207F0`).

## Empezar a jugar

**Necesitas** Windows 10 u 11 (64 bits), una gráfica con Vulkan 1.3 y sus controladores al día, y unos 7 GB libres. No hay que instalar
nada más.

Hay dos formas de instalarlo. Las dos compilan el juego en tu computadora a partir de tu copia: medio minuto en un procesador de 20
hilos, unos minutos en uno modesto.

### Con RecompLauncher

1. Abre [la página de Brick Band](https://recomplauncher.com/game/brickband) en [RecompLauncher](https://recomplauncher.com) e
   instálalo.
2. Elige tu `.iso`, o la carpeta del juego, y pulsa **Set Up**.
3. Pulsa **Play**. Se abre Brick Band Launcher: crea tu perfil y pulsa ahí **Jugar**.

RecompLauncher mantiene el juego actualizado.

### Con Brick Band Launcher

1. **Descarga** el zip de la [última versión](https://github.com/ArtixXery/brickband/releases/latest), extráelo y abre
   `Brick Band Launcher.exe`.
2. **Elige tu juego**: el `.iso` o el `default.xex`. El launcher comprueba que sea el correcto.
3. **Elige dónde instalarlo** y pulsa **Instalar**.
4. **Ábrelo**, crea tu perfil y pulsa **Jugar**. Ya puedes borrar el zip y su carpeta.

**Para actualizar**, extrae el zip nuevo encima del juego instalado. El launcher vuelve a compilarlo solo; tus partidas y ajustes se
conservan.

### La primera vez en el juego

Pulsa Start (Enter en el teclado), deja que el juego cree su partida y calibra el audio cuando te lo ofrezca, para que las notas
coincidan con lo que oyes.

## Controles

| | Verde | Rojo | Amarillo | Azul | Naranja | Overdrive | Palanca | Pausa |
|---|---|---|---|---|---|---|---|---|
| **Mando** | LT | LB | RB | RT | A | Back o la cruceta | Cualquier stick | Start |
| **Teclado** | D | F | J | K | L | Espacio | Flecha derecha | Enter |

**No hay que rasguear:** pulsa el traste cuando su nota llegue a la línea, como con mando en Guitar Hero III. Si prefieres rasguear con
la cruceta, elige **Guitarra · Xbox 360** como estilo de juego en **Controles**.

- **Las guitarras** de Xbox 360 se tocan como en la consola.
- **El teclado** está apagado hasta que lo actives en **Controles**. Ahí se puede cambiar cada botón.
- **Para salir**, elige **Salir del juego** en el menú principal o en el de pausa.

## Qué mejora respecto al original

**Se ve mejor**
- **Gráficos nativos:** dibujados con Vulkan a la resolución de tu pantalla, o por encima, con SMAA o FXAA.
- **Reescalado:** AMD FSR 3.1, NVIDIA DLSS y DLAA, FSR 1 y NIS, para pantallas 4K o gráficas modestas.
- **Más cuadros por segundo:** de 60 a 240 FPS, con la banda y el escenario en cada cuadro.
- **Pantallas anchas:** el escenario llena las pantallas 21:9 y 16:10; la pista de notas y los menús conservan su forma.
- **Oclusión ambiental**, filtrado de texturas 16x y [paquetes de texturas](docs/textures.md).
- **Un interruptor para cada efecto:** grano de película, resplandor, profundidad de campo, colores y estelas.

<p align="center">
  <img src="docs/images/ultrawide.jpg" alt="Una canción en una pantalla 21:9"><br>
  <sub>Una canción a 21:9</sub>
</p>

<p align="center">
  <img src="docs/images/comparison.jpg" alt="El mismo personaje con ambos renderizadores"><br>
  <sub>Los 1280x720 de la consola (izquierda) y Brick Band (derecha), en la misma ventana de 1080p</sub>
</p>

**Está hecho para PC**
- **Steam Deck:** totalmente compatible. Funciona con Proton y los controles de la propia Deck, a pantalla completa.
- **Cualquier mando** o el teclado, además de las guitarras de la consola.
- **Perfiles y logros**, y un contador de FPS, simple o con gráfica.
- **Cinco idiomas:** inglés, francés, alemán, italiano y español.
- **Una salida:** Salir del juego, en los propios menús del juego.

**Corregido por el camino:** canciones que nunca terminaban de cargar, un núcleo del procesador ocupado sin necesidad y un fallo que
podía dejar el juego sin sonido.

<table>
  <tr>
    <td><img src="docs/images/song-2.jpg" alt="La batería de cerca"></td>
    <td><img src="docs/images/song-3.jpg" alt="Notas de Overdrive"></td>
  </tr>
</table>

## Brick Band Launcher

Todo se configura aquí, con el ratón, el teclado o un mando. El launcher vuelve cuando sales del juego. El bloque azul de arriba a la
derecha cambia su idioma.

<p align="center"><img src="docs/images/launcher-home.jpg" alt="La página principal del launcher"></p>

<details>
<summary><b>Más imágenes</b></summary>

<table>
  <tr>
    <td><img src="docs/images/launcher-graphics.jpg" alt="Opciones gráficas"></td>
    <td><img src="docs/images/launcher-effects.jpg" alt="Efectos de pantalla"></td>
  </tr>
</table>

</details>

## Estado

**100 % jugable.**

**Sin probar todavía:** micrófono y batería.

## Consejos

- **¿"Windows protegió su PC"?** Los programas no están firmados. Pulsa **Más información** y luego **Ejecutar de todas formas**.
- **¿La imagen se ve mal?** Prueba **Ajustes > Gráficos > Renderizador > Xenos**, más lento, que emula la consola.
- **Un tirón la primera vez que sale un efecto** es su shader compilándose. No se repite.
- **¿El launcher no acepta tu copia?** Hace falta la versión del disco cuyo `default.xex` tiene CRC32 `690A0CF1`. Las demás todavía
  no funcionan.

## ¿Encontraste un problema?

Abre un [issue](https://github.com/ArtixXery/brickband/issues) con:
- en qué parte del juego pasó, y una captura si puedes;
- tu gráfica y la versión de su controlador;
- los últimos archivos de la carpeta `logs`, junto al juego, con los `crash_…` si se cerró solo.

## Cómo está hecho

Brick Band es una *recompilación estática*: el código de Xbox 360 del juego se traduce a C++ y se compila para PC, sobre el
[ReXGlue SDK](https://github.com/rexglue/rexglue-sdk). La descarga no trae nada de ese código. Trae las herramientas que lo traducen y
compilan en tu computadora, a partir de tu copia ([cómo](gamekit/README.md)).

Para compilar el proyecto y leer las notas técnicas, consulta el [README en inglés](README.md#under-the-hood).

## Agradecimientos

- [@ElGuslml](https://github.com/ElGuslml): este proyecto partió de RB2Recomp, y usa su launcher y
  [NativeXRenderer](https://github.com/ElGuslml/NativeXRenderer).
- El [ReXGlue SDK](https://github.com/rexglue/rexglue-sdk), cuyo runtime viene de [Xenia](https://xenia.jp).
- [RecompLauncher](https://recomplauncher.com), por tener el juego en su catálogo.
- Todas las personas que prueban el juego y cuentan lo que encuentran.

Todas las personas cuyo trabajo está aquí: [CREDITS.md](CREDITS.md).

## Licencia

[MIT](LICENSE). Los demás componentes conservan sus licencias: [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). El juego original, su
música y sus marcas pertenecen a sus dueños.
