#!/bin/sh
# Builds the game from Git Bash, with the tools winget installed: sh scripts/build.sh [more cmake --build arguments]
cd "$(dirname "$0")/.." || exit 1
ninja_dir=$(ls -d "$(cygpath -u "$LOCALAPPDATA")"/Microsoft/WinGet/Packages/Ninja-build.Ninja_*/ 2>/dev/null | head -1)
PATH="/c/Program Files/CMake/bin:/c/Program Files/LLVM/bin:$ninja_dir:$PATH"
mkdir -p out
[ -f out/build/win-amd64-release/build.ninja ] || cmake --preset win-amd64-release || exit 1
cmake --build --preset win-amd64-release "$@" > out/build.log 2>&1
result=$?
grep -nE -A4 ' error: |^FAILED: |ninja: error|undefined symbol' out/build.log | cut -c1-400 | head -40
echo "build exit $result (out/build.log)"
exit $result
