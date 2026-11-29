"""Derive a short soft tap from the supplied knock; preserve all prior samples.

Optional asset regeneration. Normal cartridge builds use audio/samples.bin.
"""
from pathlib import Path
import ctypes as C,json,hashlib,subprocess
import numpy as np
base=Path(__file__).resolve().parent
build=base/'build';build.mkdir(exist_ok=True)
subprocess.run(['gcc','-O3','-shared','-fPIC',str(base/'audio_codec.c'),'-o',str(build/'audio_codec.so')],check=True)
codec=C.CDLL(str(build/'audio_codec.so'))
for name in ['encode','decode']:getattr(codec,name).argtypes=[C.c_void_p,C.c_void_p,C.c_int,C.c_int]
meta=json.loads((base/'audio/audio.json').read_text())
raw=bytearray((base/'audio/samples.bin').read_bytes())
hit=meta['hit'];source=np.frombuffer(bytes(raw[hit['start']:hit['end']+1]),dtype=np.uint8)
pcm=np.zeros(len(source)*2,dtype=np.int16)
codec.decode(source.ctypes.data,pcm.ctypes.data,len(pcm),0)
soft=np.convolve(pcm[:1024].astype(float),np.ones(5)/5,mode='same')*.65
soft[:32]*=np.linspace(0,1,32)
soft[256:]*=np.linspace(1,0,len(soft)-256)
soft=np.round(np.clip(soft,-32000,32000)).astype(np.int16)
encoded=np.zeros(len(soft)//2,dtype=np.uint8)
codec.encode(soft.ctypes.data,encoded.ctypes.data,len(soft),0)
start=(meta['win']['end']+256)&~255
assert start+len(encoded)<len(raw)-4
raw[start:start+len(encoded)]=encoded.tobytes()
meta['hit_soft']={'start':start,'end':start+len(encoded)-1,'rate':500000/27,'encoded_seconds':len(soft)/(500000/27),'source':'Shortened, gently filtered/enveloped derivative of hit','source_encoded_sha256':hashlib.sha256(source.tobytes()).hexdigest(),'codec':'ADPCM-A','bytes':len(encoded)}
(base/'audio/samples.bin').write_bytes(raw)
(base/'audio/audio.json').write_text(json.dumps(meta,indent=2)+'\n')
print(json.dumps(meta['hit_soft'],indent=2))
