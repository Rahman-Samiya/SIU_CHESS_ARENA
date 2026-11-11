#!/usr/bin/env bash
# Incremental developer build for Git Bash / MSYS (same flags as build.bat).
# Usage: ./build.sh [run]
#        BUILD_DIR=build/mydir ./build.sh     (separate output directory)
set -e
cd "$(dirname "$0")"
DEVCPP_BIN="/c/Program Files (x86)/Dev-Cpp/MinGW64/bin"
export PATH="$DEVCPP_BIN:$PATH"
CXX=g++.exe
FLAGS="-m32 -std=c++11 -O2 -Wall -DNOMINMAX -Isrc -Ithird_party/winbgim"
OUT="${BUILD_DIR:-build}"

mkdir -p build/obj/bgi "$OUT/obj"
if [ ! -f build/libwinbgim.a ]; then
  for f in drawing misc mouse palette text winbgi winthread; do $CXX -m32 -O2 -w -c third_party/winbgim/$f.cxx -o build/obj/bgi/$f.o; done
  for f in file dibutil; do $CXX -m32 -O2 -w -x c++ -c third_party/winbgim/$f.c -o build/obj/bgi/$f.o; done
  ar rcs build/libwinbgim.a build/obj/bgi/*.o
fi

OBJS=()
pids=()
for src in $(find src -name '*.cpp' | sort); do
  obj="$OUT/obj/${src//\//_}"; obj="${obj%.cpp}.o"
  OBJS+=("$obj")
  # rebuild when the source or any header is newer than the object
  if [ ! -f "$obj" ] || [ "$src" -nt "$obj" ] || [ -n "$(find src -name '*.h' -newer "$obj" | head -1)" ]; then
    echo "  CXX $src"
    $CXX $FLAGS -c "$src" -o "$obj" &
    pids+=($!)
  fi
done
fail=0
for p in "${pids[@]}"; do wait "$p" || fail=1; done
[ $fail -eq 0 ] || { echo "BUILD FAILED"; exit 1; }

$CXX -m32 "${OBJS[@]}" -o "$OUT/SIU_Chess_Arena.exe" -static -static-libgcc -static-libstdc++ \
  -Lbuild -lwinbgim -lgdi32 -lcomdlg32 -luuid -loleaut32 -lole32 -lwinmm -mwindows
echo "Build OK: $OUT/SIU_Chess_Arena.exe"
if [ "$1" = "run" ]; then "$OUT/SIU_Chess_Arena.exe"; fi
