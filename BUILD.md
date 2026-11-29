# Building Neo-Air-Hockey Plus

The shipped generated files are sufficient to compile; no ROM or BIOS is used.

- Native Linux test core: `sh build.sh native`
- Windows x64 core with an installed MinGW-w64 GCC: `sh build.sh windows`
- A locally extracted Debian GCC12 MinGW tree can be selected with `MINGW_ROOT=/path/to/usr`.
- Regenerate artwork/audio/simulation first: `sh build.sh native --regenerate`.
  Regeneration requires Python 3, Pillow, DejaVu fonts at their normal Linux paths,
  and native GCC for the provided ADPCM codec. Audio source recordings are not required.
- Tests: from `Tests`, run `python3 test_core.py` and `python3 test_physics.py`.
  Tests additionally require NumPy, Pillow and GCC. They use temporary save directories;
  no example profiles or synthetic match results are installed into the game.

`generated/assets.bin` embeds RGB table art, grayscale font atlases, RGBA sprites,
then signed 16-bit PCM decoded from the included v0.6 ADPCM samples.
`generated/assets.S` includes that blob directly; no runtime image/audio libraries
are needed. A full asset regeneration produces byte-identical assets on the same
font/Pillow toolchain. Binary timestamps are suppressed in the Windows link step.

`generate.py` extracts the original simulation functions from the included
`reference/Source/game/game.c`. The port fixes integer types to 32 bits, replaces
memory-mapped input with per-port data, and stubs the old scene hook. Collision,
CPU, aim guard, serving and movement arithmetic remain the original code.
`core.c` supplies the libretro interface, native menus, HD rendering, audio mixer,
profile persistence and native match phase transitions. Compile with `-fwrapv`;
do not enable unsafe floating-point or overflow optimizations.

The reference directory preserves the supplied v0.6 cartridge sources and sample
metadata for attribution and comparison. Its old ROM build scripts describe the
cartridge build, not this HD build. No FBNeo emulator code is linked into this
native core. The libretro API header carries its own MIT license in the header.

Runtime: fixed 60 Hz simulation, 44100 Hz stereo output, 1920x1080
XRGB8888 software video. Positions stay in original fixed-point units. The field
is x120..1800, y140..980; original 280x140 maps uniformly at 6x. Mallet radius is
42 pixels and puck radius 30; decorative shadows extend outside physical circles.
Music and hit cues use the existing source samples, decoded to PCM. Native mixing
and sample-rate conversion replace hardware YM2610 playback, so this does not
claim sample-exact equivalence to the emulated chip's final mixed waveform.

Arcade Royale v0.2 adds `royale_assets.py` and `art/royale-title.png`; assets
regeneration additionally needs DejaVuSerif-Bold.ttf (same font license). The
original title image is retained unchanged as source; import scales it to the
1920x1080 framebuffer. Menu controls, text, selections and HUD are native C.
The v0.6 segment coordinate list and masks are redrawn at 3x for the HUD and
2x for countdowns. Version-1 profiles/states are imported; v0.3 writes database/state version 2.
Optional upgrade test: `python3 Tests/test_upgrade.py /path/to/previous-test-core.so`.

V0.3 adds a native stats picker and guarded deletion. The legacy database and
App layouts are retained as separate import structures. New records include
Stats solo[32][3]. Save states include difficulty and a deletion epoch.

The generated simulation now dispatches ai_think through cpu_think. Easy calls
the original thinker unchanged; Medium/Hard tuning lives in core.c. Puck and
mallet collision arithmetic remain unchanged. Regenerate with generate.py to
retain the CPU dispatch hook. Tests/test_features.py accepts an optional legacy
database path; it uses temporary copies and never changes the source database.
