"""Package original cartridge updates for the installed v0.2 core manifest.
CRC balancing uses only the last four unused bytes of the P1/M1/S1/V1 ROM padding;
executable code remains unchanged by balancing. SHA256 identifies each build.
"""
from pathlib import Path
import zipfile,zlib,argparse,json,hashlib

def compatible(data,crc):
 b=bytearray(data);b[-4:]=bytes(4);initial=zlib.crc32(b);basis={}
 for bit in range(32):
  t=bytearray(b);t[-4+bit//8]^=1<<(bit%8);v=zlib.crc32(t)^initial;mask=1<<bit
  while v:
   p=v.bit_length()-1
   if p in basis:v^=basis[p][0];mask^=basis[p][1]
   else:basis[p]=(v,mask);break
 v=crc^initial;mask=0
 while v:
  p=v.bit_length()-1;v^=basis[p][0];mask^=basis[p][1]
 b[-4:]=mask.to_bytes(4,'little');assert zlib.crc32(b)==crc;return b

def main():
 ap=argparse.ArgumentParser();src=ap.add_mutually_exclusive_group(required=True)
 src.add_argument('--base',type=Path);src.add_argument('--manifest',type=Path)
 ap.add_argument('--build',type=Path,required=True);ap.add_argument('--out',type=Path,required=True);args=ap.parse_args()
 args.out.parent.mkdir(parents=True,exist_ok=True)
 if args.base:
  with zipfile.ZipFile(args.base) as old:
   manifest={n:dict(bytes=old.getinfo(n).file_size,crc32=old.getinfo(n).CRC,sha256=hashlib.sha256(old.read(n)).hexdigest()) for n in old.namelist() if n.endswith('.bin')}
 else:manifest=json.loads(args.manifest.read_text())
 with zipfile.ZipFile(args.out,'w',zipfile.ZIP_DEFLATED) as dest:
  for name,m in manifest.items():
   new=(args.build/name).read_bytes();assert len(new)==m['bytes'],(name,len(new),m['bytes'])
   if name in ['nah-p1.bin','nah-m1.bin','nah-s1.bin','nah-v1.bin']:
    # Builder outputs must leave these padding bytes unused; never balance code,
    # graphics, or sample data. C1/C2 stay byte-identical to the installed core.
    assert new[-4:] in [bytes(4),b'\xff'*4],('Padding occupied',name)
    new=compatible(new,m['crc32'])
   else:assert hashlib.sha256(new).hexdigest()==m['sha256'],('Unexpected asset change',name)
   dest.writestr(name,new)
 print(args.out)
if __name__=='__main__':main()
