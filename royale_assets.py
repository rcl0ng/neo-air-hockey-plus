"""Arcade Royale asset import and deterministic Art Deco UI decoration.
The approved source artwork is preserved under art/. Live controls stay in C.
"""
from PIL import Image,ImageDraw,ImageFilter
import struct,math

def make_royale(emit,rgba,base):
    title=Image.open(base/'art/royale-title.png').convert('RGB').resize((1920,1080),Image.Resampling.LANCZOS)
    def rgb(name,im):
        raw=im.tobytes();p=bytearray(len(raw)//3*4)
        p[0::4]=raw[2::3];p[1::4]=raw[1::3];p[2::4]=raw[0::3];p[3::4]=b'\xff'*(len(raw)//3)
        emit(name,p,'uint32_t')
    rgb('title_pixels',title)
    # Menu composition is live/native. Import only the ornamental side columns
    # from the title artwork, leaving the complete central area clear for text.
    im=Image.new('RGB',(1920,1080));d=ImageDraw.Draw(im)
    for y in range(1080):
        glow=1-abs(y-360)/1000
        d.line((0,y,1920,y),fill=(5,int(26+17*glow),int(29+15*glow)))
    im.paste(title.crop((0,0,205,1080)),(0,0));im.paste(title.crop((1715,0,1920,1080)),(1715,0))
    d=ImageDraw.Draw(im)
    for x in range(220,1700,32):
        d.line((960,35,x,215),fill=(14,46,45),width=1)
    for x in (12,25,204,215,1705,1716,1895,1908):d.line((x,20,x,1060),fill=(172,132,63),width=2)
    for y in (14,24,995,1005,1065):d.line((22,y,1898,y),fill=(181,139,63),width=2)
    for x in range(260,1680,64):
        d.ellipse((x,24,x+8,32),fill=(121,94,49));d.ellipse((x+2,25,x+6,29),fill=(255,230,158))
    # Stepped fan motifs at bottom, safely outside the text rectangle.
    for x in (295,1625):
        for k in range(6):
            dx=(k-2.5)*20;d.line((x,970,x+dx,915-abs(dx)),fill=(66,79,57),width=2)
        d.polygon([(x-17,966),(x,950),(x+17,966),(x,982)],fill=(174,135,63))
    rgb('menu_pixels',im)
    # Same rectangular segment coordinates and bit masks as v0.6 assets.py,
    # redrawn at native 3x / 2x scale, with inactive segments and beveled faces.
    segments=[(5,2,18,5),(18,5,21,14),(18,17,21,26),(5,26,18,29),(2,17,5,26),(2,5,5,14),(5,14,18,17)]
    patterns=[63,6,91,79,102,109,125,7,127,111]
    for scale,prefix in [(3,'score'),(2,'countdown')]:
        for value in range(10):
            a=Image.new('RGBA',(24*scale,32*scale));q=ImageDraw.Draw(a)
            for j,box in enumerate(segments):
                x0,y0,x1,y1=[v*scale for v in box];on=bool(patterns[value]&(1<<j))
                q.rounded_rectangle((x0,y0,x1,y1),radius=scale,fill=(96,63,18,255) if on else (13,63,57,255))
                if on:
                    q.rounded_rectangle((x0,y0,x1-1,y1-1),radius=scale,fill=(255,218,101,255))
                    q.line((x0+scale,y0,x1-scale,y0),fill=(255,255,224,255),width=max(1,scale//2))
                    q.line((x0,y0+scale,x0,y1-scale),fill=(255,240,169,255),width=1)
                    q.line((x0+scale,y1-1,x1-scale,y1-1),fill=(201,137,36,255),width=1)
            rgba(prefix+'_'+str(value),a)
