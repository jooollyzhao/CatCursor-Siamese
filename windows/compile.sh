#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
src="$PWD"
build="$1"
python3 generate.py "$build"
cp app.manifest app.rc "$build/"
cd "$build"
# Reader only. No stdio, compression or archive writer.
zipflags=(-DMINIZ_NO_STDIO -DMINIZ_NO_TIME -DMINIZ_NO_DEFLATE_APIS -DMINIZ_NO_ZLIB_APIS)
sources=(miniz.c miniz_tinfl.c miniz_zip.c)
if [[ -n "${2:-}" ]]; then
  cc -O2 "${zipflags[@]}" -c "${sources[@]}"
  c++ -std=c++17 -O2 -I. "${zipflags[@]}" "$src/tests/player.cpp" miniz*.o -o test-player
  ./test-player "$2"
fi
x86_64-w64-mingw32-gcc -O2 "${zipflags[@]}" -c "${sources[@]}"
x86_64-w64-mingw32-windres -i app.rc -o app.res.o -O coff
x86_64-w64-mingw32-g++ -std=c++17 -O2 -municode -DUNICODE -D_UNICODE -mwindows -I. "${zipflags[@]}" \
  -Wall -Wextra -Wno-unknown-pragmas -Wno-cast-function-type -finput-charset=UTF-8 -fexec-charset=UTF-8 \
  -ffunction-sections -fdata-sections -Wl,--no-insert-timestamp -Wl,--gc-sections -Wl,--nxcompat -Wl,--dynamicbase \
  -static -static-libgcc -static-libstdc++ -s "$src/main.cpp" app.res.o miniz*.o \
  -o CatCursor-Siamese.exe -lgdi32 -luser32 -lshcore -lshell32 -lole32 -luuid -lwinhttp -lbcrypt
