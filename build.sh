#!/bin/sh
set -eu
cd "$(dirname "$0")"
mode=${1:-windows}
if [ "${2:-}" = "--regenerate" ]; then python3 generate.py; fi
case "$mode" in
 native)
  "${CC:-gcc}" -std=c99 -shared -fPIC -O2 -fwrapv -DNAH_TEST core.c generated/assets.S music.S -lm -o ../Tests/neoairhockey_plus_libretro.so
  ;;
 windows)
  if [ -n "${MINGW_ROOT:-}" ]; then
   "$MINGW_ROOT/bin/x86_64-w64-mingw32-gcc-posix" \
    -B"$MINGW_ROOT/lib/gcc/x86_64-w64-mingw32/12-posix/" \
    -B"$MINGW_ROOT/x86_64-w64-mingw32/bin/" \
    -I"$MINGW_ROOT/x86_64-w64-mingw32/include" \
    -L"$MINGW_ROOT/x86_64-w64-mingw32/lib" \
    -std=c99 -shared -O2 -fwrapv -static-libgcc -s -Wl,--no-insert-timestamp core.c generated/assets.S music.S -lm \
    -o ../RetroBat/emulators/retroarch/cores/neoairhockey_plus_libretro.dll
  else
   "${CC:-x86_64-w64-mingw32-gcc}" -std=c99 -shared -O2 -fwrapv -static-libgcc -s -Wl,--no-insert-timestamp core.c generated/assets.S music.S -lm -o ../RetroBat/emulators/retroarch/cores/neoairhockey_plus_libretro.dll
  fi
  ;;
 *) echo 'Usage: sh build.sh native|windows [--regenerate]' >&2; exit 1;;
esac
