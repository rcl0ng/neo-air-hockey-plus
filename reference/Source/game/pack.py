from pathlib import Path
import zipfile,zlib,struct
p=Path(__file__).parent/'build'
b=(p/'game.bin').read_bytes().ljust(0x20000,b'\xff');assert len(b)==0x20000
swap=bytearray(b);swap[0::2]=b[1::2];swap[1::2]=b[0::2];(p/'nah-p1.bin').write_bytes(swap)
import subprocess,sys
subprocess.run([sys.executable,str(Path(__file__).parent/'sound_driver.py')],check=True)
names=['nah-p1.bin','nah-s1.bin','nah-c1.bin','nah-c2.bin','nah-m1.bin','nah-v1.bin']
with zipfile.ZipFile(p/'neairhky.zip','w',zipfile.ZIP_DEFLATED) as out:
 for n in names:out.writestr(n,(p/n).read_bytes())
roms=[]
for idx,n in enumerate(names):
 typ=[1,2,3,3,4,5][idx];flags='BRF_ESS | BRF_PRG' if typ in [1,4] else 'BRF_SND' if typ==5 else 'BRF_GRA'
 roms.append('\t{ "%s", 0x%06x, 0x%08x, %d | %s },'%(n,(p/n).stat().st_size,zlib.crc32((p/n).read_bytes()),typ,flags))
(p/'driver.inc').write_text('''// Neo-Air-Hockey original homebrew v0.2
static struct BurnRomInfo neairhkyRomDesc[] = {
'''+ '\n'.join(roms)+'''
};
STDROMPICKEXT(neairhky, neairhky, neogeo)
STD_ROM_FN(neairhky)
struct BurnDriver BurnDrvNeairhky = {
 "neairhky", NULL, "neogeo", NULL, "2026",
 "Neo-Air-Hockey (HB, v0.2)\\0", NULL, "RC Long / original homebrew", "Neo Geo MVS",
 NULL, NULL, NULL, NULL,
 BDF_GAME_WORKING | BDF_HOMEBREW, 2, HARDWARE_SNK_NEOGEO, GBF_BALLPADDLE, 0,
 NULL, neairhkyRomInfo, neairhkyRomName, NULL, NULL, NULL, NULL, neogeoInputInfo, neogeoDIPInfo,
 NeoInit, NeoExit, NeoFrame, NeoRender, NeoScan, &NeoRecalcPalette,
 0x1000, 320, 224, 10, 7
};
''')
print('ROM bytes',sum((p/n).stat().st_size for n in names))
