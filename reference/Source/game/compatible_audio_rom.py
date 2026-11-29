"""Build a ROM-only sound fix for the unchanged Neo-Air-Hockey v0.2 core.
Balances the existing M1 manifest CRC using four non-executable padding bytes.
This preserves loader compatibility, not binary identity or authenticity.
"""
from pathlib import Path
import zipfile,zlib,argparse
root=Path(__file__).resolve().parent.parent
ap=argparse.ArgumentParser()
ap.add_argument('--base',type=Path,default=root/'release/Neo-Air-Hockey_v0.2/ROMs/neairhky.zip')
ap.add_argument('--m1',type=Path,default=root/'game/build/nah-m1.bin')
ap.add_argument('--out',type=Path,default=root/'tests/neairhky.zip')
a=ap.parse_args();new=a.m1.read_bytes()
with zipfile.ZipFile(a.base) as z:
 info=z.getinfo('nah-m1.bin');expected=info.CRC;assert len(new)==info.file_size
 b=bytearray(new);b[-4:]=bytes(4);base=zlib.crc32(b);basis={}
 for bit in range(32):
  t=bytearray(b);t[-4+bit//8]^=1<<(bit%8);v=zlib.crc32(t)^base;mask=1<<bit
  while v:
   p=v.bit_length()-1
   if p in basis:v^=basis[p][0];mask^=basis[p][1]
   else:basis[p]=(v,mask);break
 v=expected^base;mask=0
 while v:
  p=v.bit_length()-1;v^=basis[p][0];mask^=basis[p][1]
 b[-4:]=mask.to_bytes(4,'little');assert zlib.crc32(b)==expected
 a.out.parent.mkdir(parents=True,exist_ok=True)
 with zipfile.ZipFile(a.out,'w',zipfile.ZIP_DEFLATED) as out:
  for name in z.namelist():out.writestr(name,b if name=='nah-m1.bin' else z.read(name))
 print('ROM-only archive',a.out,'M1 CRC',hex(expected),'padding',b[-4:].hex())
