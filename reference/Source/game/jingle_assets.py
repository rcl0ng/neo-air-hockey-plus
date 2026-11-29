"""Append supplied start/win clips in unused VROM space; preserve existing sounds.
Rebuilding needs only audio/samples.bin. Run this with --horn and --win to reconvert.
"""
from pathlib import Path
import subprocess,ctypes as C,numpy as np,json,hashlib,argparse
base=Path(__file__).resolve().parent;out=base/'build';asset=base/'audio'
ap=argparse.ArgumentParser();ap.add_argument('--horn',required=True);ap.add_argument('--win',required=True);args=ap.parse_args()
subprocess.run(['gcc','-O3','-shared','-fPIC',str(base/'audio_codec.c'),'-o',str(out/'audio_codec.so')],check=True)
lib=C.CDLL(str(out/'audio_codec.so'));lib.encode.argtypes=[C.c_void_p,C.c_void_p,C.c_int,C.c_int]
meta=json.loads((asset/'audio.json').read_text());rom=bytearray((asset/'samples.bin').read_bytes());offset=0x350000
for key,path,duration in [('start',args.horn,1.719841),('win',args.win,8.0)]:
 # YM2610 ADPCM-A rate = 8MHz / 432; ffmpeg integer resample differs <0.003%.
 raw=subprocess.run(['ffmpeg','-v','error','-i',path,'-ac','1','-ar','18519','-f','f32le','-'],stdout=subprocess.PIPE,check=True).stdout
 a=np.frombuffer(raw,dtype='<f4').astype(np.float64);a*=.82/max(1e-9,np.max(np.abs(a)))
 a[:93]*=np.linspace(0,1,93);a[-185:]*=np.linspace(1,0,185)
 a=np.pad(a,(0,(-len(a))%512));pcm=np.round(np.clip(a,-.99,.99)*32767).astype(np.int16)
 dst=np.zeros(len(a)//2,dtype=np.uint8);lib.encode(pcm.ctypes.data,dst.ctypes.data,len(a),0)
 assert offset+len(dst)<len(rom)-4
 rom[offset:offset+len(dst)]=dst.tobytes()
 meta[key]=dict(start=offset,end=offset+len(dst)-1,bytes=len(dst),source_seconds=duration,encoded_seconds=len(a)/(8000000/432),source_name=Path(path).name,source_sha256=hashlib.sha256(Path(path).read_bytes()).hexdigest(),codec='ADPCM-A',rate=8000000/432)
 offset+=len(dst)
(asset/'samples.bin').write_bytes(rom);(asset/'audio.json').write_text(json.dumps(meta,indent=2)+'\n')
print(json.dumps({k:meta[k] for k in ['start','win']},indent=2))
