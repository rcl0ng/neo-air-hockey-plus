"""Convert supplied WAVs into native YM2610 sample ROM (no host-side streaming)."""
from pathlib import Path
import subprocess,ctypes as C,numpy as np,json,hashlib,wave
base=Path(__file__).resolve().parent;out=base/'build';asset=base/'audio';asset.mkdir(exist_ok=True);out.mkdir(exist_ok=True)
# Prebuilt converted assets are included for rebuilding without the source WAVs.
import argparse
ap=argparse.ArgumentParser();ap.add_argument('--music');ap.add_argument('--hit');args=ap.parse_args()
if not(args.music and args.hit):
 assert (asset/'samples.bin').exists(), 'Run audio_assets.py --music MUSIC.wav --hit HIT.wav first'
 raise SystemExit(0)
subprocess.run(['gcc','-O3','-shared','-fPIC',str(base/'audio_codec.c'),'-o',str(out/'audio_codec.so')],check=True)
lib=C.CDLL(str(out/'audio_codec.so'));lib.encode.argtypes=[C.c_void_p,C.c_void_p,C.c_int,C.c_int]
def load(path,rate):
 p=subprocess.run(['ffmpeg','-v','error','-i',str(path),'-ac','1','-ar',str(rate),'-f','f32le','-'],stdout=subprocess.PIPE,check=True)
 return np.frombuffer(p.stdout,dtype='<f4').astype(np.float64)
def encode(a,mode):
 # Pad the PCM before encoding, retaining the codec predictor through the tail.
 a=np.pad(a,(0,(-len(a))%512));pcm=np.round(np.clip(a,-.99,.99)*32767).astype(np.int16)
 dst=np.zeros(len(a)//2,dtype=np.uint8);lib.encode(pcm.ctypes.data,dst.ctypes.data,len(a),mode);return dst.tobytes()
music=load(args.music,22050);hit=load(args.hit,18519)
# Preserve the complete music. Short fades make the full-track restart gentle.
music*=.80/max(1e-9,np.max(np.abs(music)))
music[:441]*=np.linspace(0,1,441);music[-4410:]*=np.linspace(1,0,4410)
# Remove near-silent lead/trail from the supplied short knock, keep its attack.
active=np.flatnonzero(np.abs(hit)>.003)
if len(active):hit=hit[max(0,active[0]-20):min(len(hit),active[-1]+200)]
hit*=.88/max(1e-9,np.max(np.abs(hit)));hit[-min(90,len(hit)):]*=np.linspace(1,0,min(90,len(hit)))
a=encode(hit,0);b=encode(music,1);start=0x10000;raw=a.ljust(start,b'\0')+b
raw=raw.ljust(1<<(len(raw)-1).bit_length(),b'\0');(asset/'samples.bin').write_bytes(raw)
info={'music':{'source':Path(args.music).name,'source_sha256':hashlib.sha256(Path(args.music).read_bytes()).hexdigest(),'rate':22050,'seconds':len(music)/22050,'start':start,'end':start+len(b)-1,'delta_n':round(22050/(8000000/144)*65536),'codec':'YM2610 ADPCM-B','loop':'complete track; short fade at beginning/end'},'hit':{'source':Path(args.hit).name,'source_sha256':hashlib.sha256(Path(args.hit).read_bytes()).hexdigest(),'rate':18519,'seconds':len(hit)/18519,'start':0,'end':len(a)-1,'codec':'YM2610 ADPCM-A'},'sample_rom_bytes':len(raw)}
(asset/'audio.json').write_text(json.dumps(info,indent=2));print(json.dumps(info,indent=2))
