#!/bin/sh
# Pictures of the launcher's pages, with a profile store and options of its own: sh scripts/launcher_shots.sh
# With 1 after it, in English (3 German, 4 French, 5 Spanish, 6 Italian). It takes the keyboard for some 12 seconds. The pictures go to out/launcher_*.png.
cd "$(dirname "$0")/.." || exit 1
B=out/build/win-amd64-release; T=out/launcher_test
rm -rf $T; mkdir -p $T/store/profiles/0123456789abcdef
cp $B/*.exe $B/*.dll $B/lrb_game.txt $T/; [ -f $B/lrb.toml ] && cp $B/lrb.toml $T/
printf 'schema = 1\ncurrent = "0123456789abcdef"\n' > $T/store/store.toml
printf 'name = "Prueba"\nmotto = ""\navatar = "fox"\ncolor = 0\ncreated = 1798000000\nlast_used = 1798000000\n' > $T/store/profiles/0123456789abcdef/profile.toml
printf 'launcher_ui_fullscreen = false\nlauncher_language = %s\n' "${1:-0}" > $T/lrb_options.toml
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/launcher_shots.ps1
grep -iE 'error|fail' $T/logs/launcher_001.log; rm -rf $T
