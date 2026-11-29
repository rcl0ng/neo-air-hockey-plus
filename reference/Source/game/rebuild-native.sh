#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
./game/build.sh >game/build.log 2>&1
python3 - <<'PY'
from pathlib import Path
p=Path('fbneo-source/src/burn/drv/neogeo/d_neogeo.cpp');p.write_text(p.read_text().split('// Neo-Air-Hockey original homebrew v')[0]+Path('game/build/driver.inc').read_text())
PY
make -C fbneo-source/src/burner/libretro -j6 SUBSET=mouse >build-native.log 2>&1
cp game/build/neairhky.zip tests/neairhky.zip
PROBE_DEVICES='[1285,1285]' PROBE_OPTIONS='{"fbneo-ir-mouse-diagnostics":"disabled"}' python3 tests/probe.py tests/neairhky.zip tests/hockey-boot.py >tests/hockey-boot.log 2>&1
