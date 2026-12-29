# Textures

**Detail.** Settings > Graphics: anisotropic filtering up to 16x, and the 3D scene's textures a half or a whole level sharper.

**Texture packs (NativeXRenderer).** Images in a `textures` folder beside `LRBRecomp.exe` (subfolders too) are drawn in place of the
game's textures, at any size. Mods > Stage turns them off (`lrb_texture_packs`). Tried with four images of 1024x1024 on a character.
No pack comes with this project: do not share the game's own textures.

An image's name starts with its texture's hash, 16 hexadecimal digits, then anything: `65F1E89CDEFA5759_shirt.png` (.png, .jpg,
.jpeg, .bmp, .tga). To find the hashes:

- `LRBRecomp.exe --native_x_renderer_texture_log=true` writes each texture's hash, format and size in the log.
- `LRBRecomp.exe --native_x_renderer_texture_dump=true` also writes the textures themselves as DDS files.
