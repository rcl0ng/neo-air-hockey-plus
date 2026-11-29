"""Generate the original cartridge's tiny Z80 driver with checked label fixups."""
from pathlib import Path
import json
base=Path(__file__).resolve().parent;out=base/'build';meta=json.loads((base/'audio/audio.json').read_text())
z=bytearray(0x20000);pc=0;labels={};fixups=[]
def emit(*values):
 global pc
 for v in values:z[pc]=v;pc+=1
def org(n):
 global pc
 pc=n
def label(n):
 assert n not in labels;labels[n]=pc
def branch(op,n):
 emit(op);fixups.append((pc,n,2));emit(0,0)
def jr(op,n):
 emit(op);fixups.append((pc,n,1));emit(0)
def call(n):branch(0xcd,n)
def reg(bank,r,v):
 emit(0x3e,r,0x1e,v);call('w'+str(bank))
# Reset and interrupt vectors. NMI only queues commands, preserving all registers;
# YM address/data pairs are always completed atomically by the main loop.
emit(0xf3);branch(0xc3,'init')
org(0x38);emit(0xfb,0xed,0x4d)
org(0x66);emit(0xf5,0xdb,0,0xfe,3);branch(0xca,'nmi_reset')
emit(0xfe,1);branch(0xca,'slot_switch')
emit(0x32,0,0xf8,0xd3,0,0x3e,0x80,0xd3,0x0c,0xf1,0xed,0x45)
# Reset must be handled directly in NMI: after an MVS BIOS handoff the Z80
# may still be executing the previous driver's RAM loop at FFFD, not our loop.
label('nmi_reset');emit(0xaf,0xd3,0);branch(0xc3,'init')
label('slot_switch');emit(0xf3,0x31,0xfc,0xff,0xaf,0xd3,0x18)
reg(1,0,0xbf);reg(0,0x10,1)
for r in [8,9,10]:reg(0,r,0)
emit(0x21,0xfd,0xff,0x36,0xc3,0x23,0x36,0xfd,0x23,0x36,0xff)
emit(0xaf,0xd3,0,0xd3,8,0x3e,1,0xd3,0x0c,0xfb,0xc3,0xfd,0xff)
assert pc<0x100
org(0x100);label('init');emit(0xf3,0x31,0xfc,0xff,0xaf,0xd3,0x18,0x32,0,0xf8,0x32,0x10,0xf8,0x32,0x11,0xf8,0x32,0x12,0xf8,0x32,0x13,0xf8)
reg(0,0x27,0x30);reg(0,0x07,0x3f)
for r in [8,9,10]:reg(0,r,0)
reg(1,0x00,0xbf);reg(1,0x01,0x3f);reg(0,0x10,1);reg(0,0x1c,0xff);reg(0,0x1c,0)
h=meta['hit'];end=h['end']>>8
for r,v in [(0x10,0),(0x18,0),(0x20,end&255),(0x28,end>>8),(0x08,0xdf)]:reg(1,r,v)
# Catch a game command arriving while initialization temporarily masks NMI.
emit(0x3e,0x80,0xd3,0x0c,0xaf,0xd3,8,0xdb,0,0x32,0,0xf8,0xd3,0)
# NMI enable. Maskable IRQ remains disabled; no timer needed.
label('loop');emit(0x3a,0,0xf8,0xb7);jr(0x28,'loop');emit(0x57,0xaf,0x32,0,0xf8,0x7a)
emit(0xfe,3);branch(0xca,'init')
emit(0xfe,0x40);branch(0xca,'music')
emit(0xfe,0x41);branch(0xca,'stop')
emit(0xfe,0x42);branch(0xca,'start_jingle')
emit(0xfe,0x43);branch(0xca,'win_jingle')
emit(0xfe,0x20);branch(0xda,'loop');emit(0xfe,0x28);branch(0xd2,'loop');branch(0xc3,'hit')
label('stop');reg(1,0,0x82);reg(0,0x10,1);branch(0xc3,'loop')
label('music');reg(1,0,0x82);reg(0,0x10,1);reg(0,0x11,0xc0)
m=meta['music'];start=m['start']>>8;end=m['end']>>8;delta=m['delta_n']
for r,v in [(0x12,start&255),(0x13,start>>8),(0x14,end&255),(0x15,end>>8),(0x19,delta&255),(0x1a,delta>>8),(0x1b,145),(0x1c,0x80),(0x1c,0),(0x10,0x90)]:reg(0,r,v)
emit(0x21,0x10,0xf8,0x34);branch(0xc3,'loop')
# Channel 0 remains the impact voice; channel 1 plays one-shot match cues.
# Stop the previous cue and ADPCM-B music before either new cue starts.
for key,counter in [('start',0x12),('win',0x13)]:
 label(key+'_jingle');reg(0,0x10,1);reg(1,0,0x82)
 cue=meta[key];start=cue['start']>>8;end=cue['end']>>8
 for r,v in [(0x11,start&255),(0x19,start>>8),(0x21,end&255),(0x29,end>>8),(0x09,0xdf)]:reg(1,r,v)
 reg(0,0x1c,2);reg(0,0x1c,0);reg(1,0,2)
 emit(0x21,counter,0xf8,0x34);branch(0xc3,'loop')
label('hit');reg(1,0,0x81);reg(0,0x1c,1);reg(0,0x1c,0)
# Soft touches select a shorter, gentler derivative; stronger hits retain the
# exact supplied knock. Both use channel 0 alongside the unchanged music.
emit(0x7a,0xfe,0x23);branch(0xd2,'hit_full')
soft=meta['hit_soft'];start=soft['start']>>8;end=soft['end']>>8
for r,v in [(0x10,start&255),(0x18,start>>8),(0x20,end&255),(0x28,end>>8)]:reg(1,r,v)
branch(0xc3,'hit_gain')
label('hit_full');start=meta['hit']['start']>>8;end=meta['hit']['end']>>8
for r,v in [(0x10,start&255),(0x18,start>>8),(0x20,end&255),(0x28,end>>8)]:reg(1,r,v)
label('hit_gain')

emit(0x7a,0xe6,7,0x87,0xc6,0xd1,0x5f,0x3e,8);call('w1') # pan L+R, strength volume17..31
reg(1,0,1);emit(0x21,0x11,0xf8,0x34);branch(0xc3,'loop')
for bank in [0,1]:
 label('w'+str(bank));emit(0xc5,0xf5,0xd3,4+bank*2,0,0,0x7b,0xd3,5+bank*2,0x06,8)
 label('delay'+str(bank));jr(0x10,'delay'+str(bank));emit(0xf1,0xc1,0xc9)
for at,n,width in fixups:
 assert n in labels,n
 if width==2:z[at:at+2]=labels[n].to_bytes(2,'little')
 else:
  off=labels[n]-(at+1);assert -128<=off<=127,(at,n,off);z[at]=off&255
(out/'nah-m1.bin').write_bytes(z);(out/'nah-v1.bin').write_bytes((base/'audio/samples.bin').read_bytes())
(out/'sound-labels.json').write_text(json.dumps(labels,indent=2))
print('Z80 driver',pc,'bytes; samples',meta['sample_rom_bytes'])
