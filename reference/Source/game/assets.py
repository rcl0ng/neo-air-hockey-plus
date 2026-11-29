from PIL import Image,ImageDraw,ImageFont
from pathlib import Path
import math,struct,random
out=Path(__file__).parent/'build';out.mkdir(exist_ok=True)
colors=[(0,0,0),(9,18,42),(12,39,79),(18,81,137),(0,192,230),(113,229,245),(248,252,255),(255,236,49),(255,158,28),(236,57,60),(117,30,46),(177,199,215),(75,104,130),(0,116,135),(218,240,240),(0,0,1)]
pal=Image.new('P',(1,1));pal.putpalette(sum((list(c) for c in colors),[])+[0]*(768-48))
def quant(im):return im.convert('RGB').quantize(palette=pal,dither=Image.Dither.NONE)
font='/usr/share/fonts/truetype/dejavu/DejaVuSans-BoldOblique.ttf'
small=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf',9)
im=Image.new('RGB',(320,224));d=ImageDraw.Draw(im)
for y in range(224):
 for x in range(320):
  b=24+int(35*(1+math.sin(x/55+y/90)))
  im.putpixel((x,y),(5,b//2,b+30))
d=ImageDraw.Draw(im)
for y in range(0,224,4):
 for x in range(y%8,320,8):d.point((x,y),fill=colors[3])
def title(t,y,size):
 f=ImageFont.truetype(font,size);bb=d.textbbox((0,0),t,font=f,stroke_width=0);w=bb[2]-bb[0];x=(320-w)//2
 d.text((x+3,y+4),t,font=f,fill=colors[15],stroke_width=5,stroke_fill=colors[15])
 d.text((x,y),t,font=f,fill=colors[7] if y<80 else colors[4],stroke_width=1,stroke_fill=colors[6])
title('Neo-',28,54);title('Air-Hockey',94,36)
for x,y in [(38,73),(259,35),(289,148),(24,125),(183,31),(126,153)]:
 d.line((x-4,y,x+4,y),fill=colors[6]);d.line((x,y-4,x,y+4),fill=colors[6])
for txt,y,col in [('POINT. SWING. SCORE.',159,5),('P1 START: VS CPU',184,6),('P2 START: TWO PLAYERS',198,7),('RC LONG / ORIGINAL HOMEBREW / v0.6',215,11)]:
 w=d.textlength(txt,font=small);d.text(((320-w)//2,y),txt,font=small,fill=colors[col])
im=quant(im);im.save(out/'title.png')
# FIX graphics: 8x8 tiles, deduplicated. Title fills FIX; game uses transparent tile 0.
fix=[bytes(32)];lookup={bytes([0]*64):0}
def fixtile(a):
 key=bytes(a.getdata())
 if key in lookup:return lookup[key]
 n=len(fix);b=bytearray(32)
 for y in range(8):
  for pair in range(4):
   off=([16,24,0,8][pair])+y
   b[off]=a.getpixel((pair*2,y)) | (a.getpixel((pair*2+1,y))<<4)
 fix.append(bytes(b));lookup[key]=n;return n
titlemap=[]
for x in range(40):
 for y in range(32):titlemap.append(fixtile(im.crop((x*8,(y-2)*8,x*8+8,(y-2)*8+8))) if 2<=y<30 else 0)
# ASCII font with transparent surrounds.
fontmap=[]
f=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf',8)
for n in range(128):
 a=Image.new('P',(8,8),0);dd=ImageDraw.Draw(a);dd.text((1,-2),chr(n) if n>=32 else ' ',font=f,fill=6);fontmap.append(fixtile(a))
# full original table background, drawn with sprites BELOW puck and mallets.
bg=Image.new('P',(320,224),1);d=ImageDraw.Draw(bg)
d.rounded_rectangle((10,36,309,199),radius=10,fill=12,outline=11,width=2)
d.rounded_rectangle((15,41,304,194),radius=5,fill=14,outline=3,width=3)
# Boundaries x20..300, y48..188. 2:1 reference proportions.
d.rectangle((20,48,299,187),fill=14)
for y in range(51,187,5):
 for x in range(23,299,5):d.point((x,y),fill=11)
d.line((160,48,160,187),fill=4,width=2);d.ellipse((138,96,182,140),outline=4,width=2)
d.ellipse((156,114,164,122),fill=3)
# goal mouths: estimated ~30% of inside width, centrally placed.
d.rectangle((12,97,20,139),fill=1);d.rectangle((299,97,307,139),fill=1)
d.line((17,97,21,97),fill=9,width=3);d.line((17,139,21,139),fill=9,width=3)
d.line((298,97,302,97),fill=4,width=3);d.line((298,139,302,139),fill=4,width=3)
d.arc((23,89,77,147),-90,90,fill=9,width=1);d.arc((243,89,297,147),90,270,fill=3,width=1)
bg.putpalette(pal.getpalette());bg.save(out/'table.png')
tiles=[Image.new('P',(16,16),0)]
for x in range(20):
 for y in range(14):tiles.append(bg.crop((x*16,y*16,x*16+16,y*16+16)))
for color in [9,3]:
 a=Image.new('P',(16,16),0);dd=ImageDraw.Draw(a);dd.ellipse((2,3,15,15),fill=12);dd.ellipse((0,0,14,14),fill=color,outline=6);dd.ellipse((4,3,10,9),fill=8 if color==9 else 4);tiles.append(a)
a=Image.new('P',(16,16),0);dd=ImageDraw.Draw(a);dd.ellipse((4,5,13,14),fill=12);dd.ellipse((2,2,12,12),fill=7,outline=8);dd.arc((4,4,10,10),180,300,fill=6);tiles.append(a)
c1=bytearray();c2=bytearray()
for a in tiles:
 b1=bytearray(64);b2=bytearray(64)
 for half,xoff in enumerate([8,0]):
  for y in range(16):
   for bit in range(8):
    v=a.getpixel((xoff+bit,y));off=half*32+y*2
    b1[off] |= (v&1)<<bit;b1[off+1]|=((v>>1)&1)<<bit
    b2[off]|=((v>>2)&1)<<bit;b2[off+1]|=((v>>3)&1)<<bit
 c1+=b1;c2+=b2
(out/'nah-c1.bin').write_bytes(c1.ljust(0x20000,b'\0'));(out/'nah-c2.bin').write_bytes(c2.ljust(0x20000,b'\0'))
# Original FIX-plane scoreboard, beveled seven-segment digits, and goal banners.
ui={}
def fmap(a):
 a=quant(a);v=[]
 for x in range(a.width//8):
  for y in range(a.height//8):v.append(fixtile(a.crop((x*8,y*8,x*8+8,y*8+8))))
 return v
def centered(dd,xy,t,f,fill,stroke=0):
 x,y,w=xy;bb=dd.textbbox((0,0),t,font=f,stroke_width=stroke)
 dd.text((x+(w-(bb[2]-bb[0]))//2-bb[0],y-bb[1]),t,font=f,fill=fill,stroke_width=stroke,stroke_fill=colors[15])
f9=ImageFont.truetype(font,9);f11=ImageFont.truetype(font,11)
for cpu in [0,1]:
 a=Image.new('RGB',(320,32),colors[1]);dd=ImageDraw.Draw(a)
 for x,c in [(8,9),(198,4)]:
  dd.rounded_rectangle((x,1,x+113,30),radius=5,fill=colors[2],outline=colors[c],width=2)
  dd.line((x+5,4,x+107,4),fill=colors[11]);dd.line((x+4,28,x+109,28),fill=colors[15])
  cx=x+13 if x==8 else x+100
  dd.ellipse((cx-7,9,cx+7,23),fill=colors[c],outline=colors[6]);dd.ellipse((cx-3,12,cx+3,18),fill=colors[7])
 centered(dd,(29,9,60),'PLAYER 1',f9,colors[6])
 centered(dd,(230,9,61),'CPU' if cpu else 'PLAYER 2',f9,colors[6])
 centered(dd,(124,4,72),'NEO AIR',f11,colors[7]);centered(dd,(124,17,72),'HOCKEY',f9,colors[4])
 ui['hud_cpu_map' if cpu else 'hud_two_map']=fmap(a)
 a.save(out/('scoreboard-cpu.png' if cpu else 'scoreboard-two.png'))
# Three columns by four rows per numeral. Red/blue panels stay in the base HUD.
segments=[(5,2,18,5),(18,5,21,14),(18,17,21,26),(5,26,18,29),(2,17,5,26),(2,5,5,14),(5,14,18,17)]
patterns=[63,6,91,79,102,109,125,7]
digitmaps=[]
for value in range(8):
 a=Image.new('RGB',(24,32),colors[2]);dd=ImageDraw.Draw(a)
 for j,box in enumerate(segments):
  dd.rounded_rectangle(box,radius=1,fill=colors[7] if patterns[value]&(1<<j) else colors[3])
  if patterns[value]&(1<<j):dd.point((box[0],box[1]),fill=colors[6])
 digitmaps+=fmap(a)
ui['score_digit_map']=digitmaps
for win in [False,True]:
 for player in [1,2]:
  h=80 if win else 48
  a=Image.new('RGB',(272,h),colors[1]);dd=ImageDraw.Draw(a);accent=9 if player==1 else 4
  dd.rounded_rectangle((1,1,270,h-2),radius=10,fill=colors[2],outline=colors[accent],width=3)
  dd.line((12,6,259,6),fill=colors[6]);dd.line((12,h-7,259,h-7),fill=colors[15],width=2)
  for x in [13,249]:
   cy=h//2
   dd.ellipse((x-4,cy-10,x+14,cy+8),fill=colors[accent],outline=colors[6],width=2)
   dd.ellipse((x+1,cy-5,x+9,cy+3),fill=colors[7])
  f=ImageFont.truetype(font,26 if win else 18)
  centered(dd,(29,12 if win else 8,214),'Player '+str(player),f,colors[6],1)
  if win:
   f=ImageFont.truetype(font,21)
   # Explicit punctuation: solid upright stem, blank gap, distinct square dot.
   centered(dd,(29,44,204),'WINS',f,colors[7],1)
   dd.rectangle((170,44,177,57),fill=colors[15]);dd.rectangle((171,44,175,55),fill=colors[7])
   dd.rectangle((170,60,177,66),fill=colors[15]);dd.rectangle((171,61,175,65),fill=colors[7])
  else:centered(dd,(29,28,214),'Has Scored',ImageFont.truetype(font,14),colors[7],1)
  if win:
   for x,y in [(31,13),(237,64)]:
    dd.line((x-3,y,x+3,y),fill=colors[6]);dd.line((x,y-3,x,y+3),fill=colors[6])
  ui[('winner' if win else 'goal')+str(player)+'_map']=fmap(a)
  a.save(out/(('winner' if win else 'goal')+str(player)+'.png'))
a=Image.new('RGB',(272,80),colors[1]);dd=ImageDraw.Draw(a)
dd.rounded_rectangle((1,1,270,78),radius=10,fill=colors[2],outline=colors[4],width=3)
centered(dd,(10,13,252),'READY!',ImageFont.truetype(font,28),colors[7],1)
centered(dd,(10,52,252),'GET YOUR MALLET READY',f11,colors[6])
ui['ready_map']=fmap(a);a.save(out/'ready.png')
# Three-row bottom panel; last-four-seconds digit sits beside the message.
for name,accent in [('neutral',11),('red',9),('blue',4)]:
 a=Image.new('RGB',(320,24),colors[1]);dd=ImageDraw.Draw(a)
 dd.rounded_rectangle((1,0,318,23),radius=5,fill=colors[2],outline=colors[accent])
 dd.line((31,3,31,20),fill=colors[accent]);dd.line((5,2,314,2),fill=colors[3])
 dd.ellipse((12,7,22,17),fill=colors[accent],outline=colors[6])
 ui['bottom_'+name+'_map']=fmap(a);a.save(out/('bottom-'+name+'.png'))
digits=[]
for accent in [9,4]:
 for value in range(1,5):
  a=Image.new('RGB',(16,24),colors[2]);dd=ImageDraw.Draw(a)
  dd.rounded_rectangle((0,1,15,22),radius=3,fill=colors[accent],outline=colors[6])
  centered(dd,(0,4,16),str(value),ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf',20),colors[6],0)
  digits+=fmap(a)
ui['countdown_digit_map']=digits
# Compact game-point plaques occupy only the centre scoreboard logo.
pointmaps=[]
for cue in range(3):
 for bright in range(2):
  accent=(9 if cue==0 else 4 if cue==1 else 7)
  edge=colors[accent] if bright else colors[10 if cue==0 else 13 if cue==1 else 8]
  a=Image.new('RGB',(80,32),colors[1]);dd=ImageDraw.Draw(a)
  dd.rounded_rectangle((1,1,78,30),radius=5,fill=colors[2],outline=edge,width=2)
  dd.line((7,4,72,4),fill=colors[11])
  centered(dd,(8,6,64),'NEXT' if cue==2 else 'GAME',f11,colors[6])
  centered(dd,(8,18,64),'GOAL!' if cue==2 else 'POINT',f11,colors[7])
  if cue==0:dd.polygon([(2,16),(8,12),(8,20)],fill=colors[9])
  if cue==1:dd.polygon([(77,16),(71,12),(71,20)],fill=colors[4])
  pointmaps+=fmap(a);a.save(out/('game-point-'+str(cue)+'-'+str(bright)+'.png'))
ui['game_point_map']=pointmaps
assert len(fix)*32 < 0x20000-4
(out/'nah-s1.bin').write_bytes(b''.join(fix).ljust(0x20000,b'\0'))
def ngcol(c):
 r,g,b=[v>>3 for v in c];return ((r&1)<<14)|((g&1)<<13)|((b&1)<<12)|((r>>1)<<8)|((g>>1)<<4)|(b>>1)
def arr(name,v):return 'const unsigned short '+name+'[] = {'+','.join(map(str,v))+'};\n'
(out/'assets.h').write_text(arr('title_map',titlemap)+arr('font_map',fontmap)+arr('palette',[ngcol(c) for c in colors])+arr('flash_palette',[ngcol(colors[6] if i==7 else colors[5] if i==8 else c) for i,c in enumerate(colors)])+''.join(arr(n,v) for n,v in ui.items()))
print(len(fix),'FIX tiles;',len(tiles),'sprite tiles')
