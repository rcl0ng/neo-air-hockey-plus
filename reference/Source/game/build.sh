#!/bin/sh
set -eu
cd "$(dirname "$0")"
export PATH="$(pwd)/../toolchain/usr/bin:$PATH"
export LD_LIBRARY_PATH="$(pwd)/../toolchain/usr/lib/x86_64-linux-gnu${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
python3 assets.py
python3 audio_assets.py
m68k-linux-gnu-as -m68000 start.S -o build/start.o
m68k-linux-gnu-gcc-12 -m68000 -O2 -ffreestanding -fno-builtin -fno-pie -fno-common -fomit-frame-pointer -c game.c -o build/game.o
m68k-linux-gnu-ld -T link.ld -Map=build/game.map build/start.o build/game.o -o build/game.elf
m68k-linux-gnu-objcopy -O binary build/game.elf build/game.bin
python3 pack.py

python3 compatible_game_rom.py --manifest compatibility-v02.json --build build --out build/neairhky.zip
