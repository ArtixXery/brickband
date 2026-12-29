<p align="center"><img src="docs/images/logo.png" width="420" alt="Brick Band"></p>

<p align="center"><b>Un juego musical de Xbox 360 de 2009, funcionando de forma nativa en Windows. Sin emulador.</b><br>
<a href="README.md">English</a> · Español</p>

<p align="center"><img src="docs/images/song-1.jpg" alt="Una canción en la estación de tren"></p>

**Brick Band** es este proyecto y su launcher. **LRB** es el nombre clave que usamos para el juego original (ID `575207F0`).
El código del propio juego se traduce a C++ con el [ReXGlue SDK](https://github.com/rexglue/rexglue-sdk) y se compila para PC.

> **Necesitas tu propia copia del juego.** Aquí no hay ninguno de sus archivos ni los habrá: por favor, no los pidas. Es un
> proyecto de fans no oficial, sin relación ni respaldo de los editores, desarrolladores o dueños de las marcas del juego.

**Estado: jugable.** Se han tocado canciones completas en juego rápido y la primera del modo historia sin problemas. Falta
probar casi toda la historia, la batería, varios jugadores y las canciones descargadas.

## Qué mejora respecto al original

| | Xbox 360 | Brick Band |
|---|---|---|
| Resolución | 1280x720 | La de tu pantalla, menor para gráficas modestas o hasta el doble de líneas (supermuestreo) |
| Cuadros por segundo | 60, con la banda y el escenario a 30 en muchos estilos | De 60 a 240, con la banda y el escenario en cada cuadro |
| Bordes | | SMAA, FXAA o el de los escaladores |
| Escalado | | AMD FSR 3.1, NVIDIA DLSS, FSR 1 y NIS, cada uno con su calidad |
| Sombras de contacto | | Oclusión ambiental, cuatro niveles |
| Texturas | | Filtro 16x, mayor detalle y [paquetes de texturas](docs/textures.md) |
| Grano, bloom, desenfoque, estilos de color, estelas | Siempre activos | Un interruptor para cada uno |
| Controles | Instrumentos | Instrumentos, cualquier mando y el teclado, [como en Guitar Hero III](docs/controllers.md) |
| En pantalla | | Contador de FPS, simple o con gráfica |
| Fuera del juego | | Launcher en cinco idiomas: opciones, perfiles, logros y carpeta de DLC |

También se corrigió: canciones que nunca terminaban de cargar, un núcleo del procesador ocupado sin necesidad y un fallo que
podía cortar el sonido.

<table>
  <tr><td><img src="docs/images/song-2.jpg" alt="El baterista de cerca"></td><td><img src="docs/images/song-3.jpg" alt="Notas de Overdrive"></td></tr>
</table>

**Los 1280x720 de la consola (izquierda) y Brick Band (derecha), en la misma ventana de 1080p:**

<img src="docs/images/comparison.jpg" alt="El mismo personaje con los dos renderizadores">

## El launcher

<img src="docs/images/launcher-home.jpg" alt="La portada del launcher">

<table>
  <tr><td><img src="docs/images/launcher-graphics.jpg" alt="Opciones gráficas"></td><td><img src="docs/images/launcher-effects.jpg" alt="Efectos de pantalla"></td></tr>
</table>

El ladrillo azul de arriba a la derecha cambia el idioma.

## Jugar por primera vez

**Necesitas** Windows 10 u 11 (64 bits), una gráfica con Vulkan, unos 7 GB libres y tu copia del juego para Xbox 360: su `.iso`,
o su carpeta extraída con `default.xex`. No hay que instalar nada más.

1. **Descarga** `BrickBand-v…-Windows-x64.zip` de Releases, extráelo y abre `Brick Band Launcher.exe`.
2. **Elige tu juego**: el `.iso` o el `default.xex`. El launcher comprueba que sea el correcto (CRC32 `690A0CF1`; otras versiones
   del disco aún no funcionan).
3. **Elige dónde instalarlo** y pulsa **Instalar**. Copia los archivos y compila el juego para tu computadora: medio minuto en un
   procesador de 20 hilos, unos minutos en uno modesto.
4. **Ábrelo**, crea tu perfil, revisa los ajustes y pulsa **Jugar**. Ya puedes borrar el zip y su carpeta.
5. **En el juego**, pulsa Start (Enter en el teclado), deja que cree su partida y calibra el audio cuando te lo ofrezca.

La descarga no contiene nada del juego, ni archivos ni código: el código se traduce y se compila en tu computadora, desde tu disco
([cómo](gamekit/README.md)).

**Con mando:** en una canción los trastes son LT, LB, RB, RT y A, y al pulsar uno suena su nota: no hay que rasguear.
**Con teclado:** actívalo en **Controles**; los trastes son D, F, J, K y L. Ambos se pueden cambiar ahí.

### Si algo sale mal

| | |
|---|---|
| La imagen se ve mal | Ajustes > Gráficos > Renderizador: **Xenos**, más lento, que emula la consola |
| Un tirón la primera vez que sale un efecto | Se está compilando su shader; no se repite |
| Las canciones se quedan en la pantalla de carga | El registro dice si tu `default.xex` es el esperado |
| El pelo o la cámara se mueven muy rápido | Más de 60 FPS es experimental: vuelve a 60 |

Los registros están en la carpeta `logs`, junto al programa.

### Compilar el proyecto

Solo para desarrollar. Necesitas unos 25 GB libres, [Git](https://git-scm.com/), [CMake](https://cmake.org/) 3.25 o superior,
[Ninja](https://ninja-build.org/), [LLVM/Clang](https://github.com/llvm/llvm-project/releases), Python 3, y las Build Tools 2022 de
Visual Studio con *Desarrollo para el escritorio con C++* y *C++ ATL*. Con tu juego extraído en `assets` (`assets/default.xex`):

```powershell
git clone --recursive <dirección de este repositorio> BrickBand
cd BrickBand
python scripts/fix_symlinks.py
cmake --preset win-amd64-release
cmake --build --preset win-amd64-release
```

El launcher queda en `out/build/win-amd64-release/`; `python scripts/package.py` hace el zip de la versión.

## Lo que aún no está

Cantar con micrófono, pantallas ultrawide, generación de cuadros y FSR 4, que AMD solo ofrece para Direct3D 12 (este
renderizador usa Vulkan). DLSS está incluido pero no se ha probado: necesita una NVIDIA RTX.

## Créditos

Partió de RB2Recomp, de [@ElGuslml](https://github.com/ElGuslml), cuyo launcher y NativeXRenderer también se usan aquí. Todas las
personas cuyo trabajo está aquí: [CREDITS.md](CREDITS.md). Licencia: [MIT](LICENSE). La documentación técnica está en
[docs](docs), en inglés.
