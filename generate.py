"""Reproducible HD artwork, font atlas, original-audio decode and gameplay port.
Requires Pillow and a native C compiler. All generated assets are embedded.
"""
from pathlib import Path
import ctypes, json, struct, subprocess, re, math
from PIL import Image, ImageDraw, ImageFont, ImageFilter

BASE=Path(__file__).resolve().parent
OUT=BASE/'generated'; OUT.mkdir(exist_ok=True)
REF=BASE/'reference/Source/game'
blob=bytearray(); declarations=[]
def emit(name,data,ctype='unsigned char'):
    while len(blob)%4: blob.append(0)
    declarations.append(f'#define {name} ((const {ctype}*)(assets_blob+{len(blob)}))')
    blob.extend(data)
def rgba(name,im): emit(name,im.tobytes())

S=2
im=Image.new('RGB',(1920*S,1080*S));d=ImageDraw.Draw(im)
for y in range(1080*S):
    v=y/(1080*S); d.line((0,y,1920*S,y),fill=(int(3+3*v),int(25+7*v),int(28+6*v)))
def rr(box,r,fill,outline=None,width=1):
    d.rounded_rectangle(tuple(int(v*S) for v in box),r*S,fill,outline,width*S)
def line(points,fill,width=1): d.line([(int(x*S),int(y*S)) for x,y in points],fill=fill,width=width*S)
rr((75,122,1845,998),30,(3,9,18))
rr((81,126,1839,994),27,(119,87,36),(255,221,137),2)
rr((94,130,1826,990),19,(9,55,49),(187,143,62),3)
# Exact physical field boundaries: x=120..1800, y=140..980.
# Rails extend around the field; bottom HUD starts at 1004.
rr((108,134,1812,986),14,(19,66,57),(231,188,97),2)
d.rectangle((120*S,140*S,1800*S,980*S),fill=(224,239,240))
for y in range(155,980,30):
    for x in range(135,1800,30): d.ellipse((x*S,y*S,(x+1.5)*S,(y+1.5)*S),fill=(171,199,204))
line([(960,140),(960,980)],(71,172,187),3)
d.ellipse((828*S,428*S,1092*S,692*S),outline=(71,172,187),width=3*S)
d.ellipse((948*S,548*S,972*S,572*S),fill=(35,118,146))
# Original post centers y=97/139 -> HD y=434/686, 252px mouth.
for x in (120,1800):
    d.rectangle(((x-9)*S,434*S,(x+9)*S,686*S),fill=(7,21,34))
    for y in range(440,686,12):line([(x-7,y),(x+7,y+7)],(44,72,89))
    for y in (434,686):d.ellipse(((x-5)*S,(y-5)*S,(x+5)*S,(y+5)*S),fill=(237,249,249),outline=(80,142,163),width=2*S)
d.arc((138*S,386*S,462*S,734*S),-90,90,fill=(212,110,130),width=2*S)
d.arc((1434*S,386*S,1782*S,734*S),90,270,fill=(86,150,190),width=2*S)
line([(60,112),(1860,112)],(202,160,81),2)
im=im.resize((1920,1080),Image.Resampling.LANCZOS)
emit('board_pixels',b''.join(struct.pack('<I',0xff000000|(r<<16)|(g<<8)|b) for r,g,b in im.getdata()),'uint32_t')
im.save(BASE.parent/'Previews/table-art.png')
from royale_assets import make_royale
make_royale(emit,rgba,BASE)

font='/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf'
bold='/usr/share/fonts/truetype/dejavu/DejaVuSerif-Bold.ttf'
fontmeta=[]
for size in (22,28,36,48,64,96):
    f=ImageFont.truetype(bold if size>=36 else font,size)
    w=size+20;h=size+24;atlas=Image.new('L',(w*95,h));ad=ImageDraw.Draw(atlas)
    widths=[]
    for i in range(95):
        c=chr(i+32);cell=Image.new('L',(w,h));cd=ImageDraw.Draw(cell)
        cd.text((0,0),c,font=f,fill=255,anchor='la')
        atlas.paste(cell,(i*w,0))
        widths.append(round(f.getlength(c)))
    emit(f'font_{size}',atlas.tobytes())
    fontmeta.append('{%d,%d,%d,font_%d,{%s}}'%(size,w,h,size,','.join(map(str,widths))))

colors=[(244,94,167),(41,194,120),(48,142,241),(245,143,53),(180,196,210),(224,181,65),(166,102,232),(229,71,84),(245,221,60)]
for i,c in enumerate(colors):
    a=Image.new('RGBA',(120*S,120*S));q=ImageDraw.Draw(a)
    q.ellipse((18*S,23*S,107*S,112*S),fill=(2,15,27,80))
    # Radius 42 exactly = original MR7 * 6; shadows are decorative.
    q.ellipse((18*S,18*S,102*S,102*S),fill=tuple(max(0,v-65) for v in c)+(255,))
    q.ellipse((19*S,18*S,101*S,96*S),fill=c+(255,),outline=(241,250,255,255),width=2*S)
    q.arc((24*S,21*S,97*S,93*S),195,320,fill=tuple(min(255,v+65) for v in c)+(255,),width=3*S)
    q.ellipse((38*S,34*S,82*S,78*S),fill=tuple(max(0,v-30) for v in c)+(255,))
    q.ellipse((40*S,32*S,80*S,71*S),fill=tuple(min(255,v+25) for v in c)+(255,),outline=tuple(min(255,v+70) for v in c)+(255,),width=S)
    rgba(f'mallet_{i}',a.resize((120,120),Image.Resampling.LANCZOS))
for flash in range(2):
    a=Image.new('RGBA',(96*S,96*S));q=ImageDraw.Draw(a)
    q.ellipse((22*S,26*S,82*S,86*S),fill=(2,15,27,70))
    q.ellipse((18*S,18*S,78*S,78*S),fill=(222,185,32,255) if not flash else (75,213,236,255))
    q.ellipse((19*S,18*S,77*S,74*S),fill=(255,226,63,255) if not flash else (248,255,255,255),outline=(255,250,179,255),width=2*S)
    q.arc((25*S,24*S,69*S,66*S),190,300,fill=(255,255,221,255),width=2*S)
    rgba(f'puck_{flash}',a.resize((96,96),Image.Resampling.LANCZOS))

# Decode the included cartridge samples. This retains the existing encoded sound,
# rather than depending on missing source recordings or substituting new audio.
subprocess.run(['gcc','-shared','-O2','-fPIC',str(REF/'audio_codec.c'),'-o',str(OUT/'codec.so')],check=True)
lib=ctypes.CDLL(str(OUT/'codec.so'));meta=json.loads((REF/'audio/audio.json').read_text());samples=(REF/'audio/samples.bin').read_bytes()
for name in ('music','hit','hit_soft','start','win'):
    m=meta[name];data=samples[m['start']:m['end']+1];n=len(data)*2
    out=(ctypes.c_int16*n)();lib.decode(data,out,n,int(name=='music'))
    emit('audio_'+name,bytes(out),'int16_t')
    declarations += [f'#define AUDIO_{name.upper()}_COUNT {n}',f'#define AUDIO_{name.upper()}_RATE {m["rate"]}']

(OUT/'assets.bin').write_bytes(blob)
(OUT/'assets.h').write_text('#include <stdint.h>\nextern const unsigned char assets_blob[];\n'+'\n'.join(declarations)+'\n'+
    'typedef struct {int size,w,h;const unsigned char *pixels;int advance[95];} Font;\nstatic const Font fonts[]={'+','.join(fontmeta)+'};\n'+
    'static const unsigned char *mallet_art[]={'+','.join(f'mallet_{i}' for i in range(9))+'};\n'+
    'static const unsigned char *score_art[]={'+','.join(f'score_{i}' for i in range(10))+'};\n'+
    'static const unsigned char *countdown_art[]={'+','.join(f'countdown_{i}' for i in range(10))+'};\n')
(OUT/'assets.S').write_text('#ifdef _WIN32\n.section .rdata,"dr"\n#else\n.section .rodata\n#endif\n.balign 16\n.global assets_blob\nassets_blob:\n.incbin "generated/assets.bin"\n#ifndef _WIN32\n.section .note.GNU-stack,"",@progbits\n#endif\n')

# Mechanically retain the v0.6 simulation. Changes are restricted to platform
# types, presentation hooks, and replacing cartridge I/O with per-port input.
src=(REF/'game.c').read_text()
keep=['ab','clamp','root','set_velocity','limit_speed','impact','mallet_impact','serve','begin','ai_random','ai_think','sample_aim','target','goal','move_mallets','end_walls','crossed_goal','physics']
def function(name):
    pat=re.search(r'(?:u32|i32|void|int) '+name+r'\([^\n]*?\)\s*\{',src)
    start=pat.start();pos=src.index('{',pat.start());level=1;end=pos+1
    while level:
        if src[end]=='{':level+=1
        elif src[end]=='}':level-=1
        end+=1
    return src[start:end]
state=re.search(r'struct State \{.*?\};',src).group()
port='/* Generated from reference/Source/game/game.c by generate.py. */\n#include <stdint.h>\ntypedef uint8_t u8;typedef uint16_t u16;typedef uint32_t u32;typedef int32_t i32;\n'
port+='\n'.join(l for l in src.splitlines() if l.startswith('#define ') and not l.startswith(('#define W(', '#define B(')))+'\n'
port+=state+'\nstatic struct State g;\nstatic u16 aim_input[2][4];\nstatic unsigned pad_input[2];\nstatic void sound(int n);\nstatic void cpu_think(int p);\nstatic void scene(void){}\nint target(int p,int axis);\n'
for name in keep:
    f=function(name)
    f=f.replace('(volatile u16*)(0x10ee00+p*8)','aim_input[p]')
    f=f.replace('~B(p?0x340000:0x300000)','pad_input[p]')
    f=f.replace('if(g.phase==1)ai_think(p);','if(g.phase==1)cpu_think(p);')
    port+=f+'\n'
(OUT/'simulation.h').write_text(port)
print('Generated',len(blob),'embedded bytes; original simulation preserved.')
