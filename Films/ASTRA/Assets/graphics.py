"""Generate film typography and calibrate instruments at 4k. Pack source artwork at 1:1."""
from PIL import Image,ImageDraw,ImageFont
from pathlib import Path
from math import *
import json,csv
root=Path(__file__).resolve().parent
canvas=Image.new("RGB",(4096,4096),'#030404')
ink=ImageDraw.Draw(canvas)
h='/System/Library/Fonts/HelveticaNeue.ttc'
dinf='/System/Library/Fonts/Supplemental/DIN Condensed Bold.ttf'
def lettering(p,message,height,space,colour='#fff6df',weight=0):
 f=ImageFont.truetype(h if weight>=0 else dinf, height,index=max(0,weight))
 x,y=p
 x-=sum(f.getlength(ch) for ch in message)*.5+(len(message)-1)*space*.5
 for ch in message:
  ink.text((x,y),ch,font=f,anchor="lm",fill=colour)
  x+=f.getlength(ch)+space
canvas.paste(Image.open(root/'Foundry.png'))
emblem=Image.open(root/'A.png')
canvas.paste(emblem,(1600,0),emblem)
# White reflective plate with black embossed DIN lettering.
ink.rounded_rectangle((0,1290,1599,1669),36,fill='#191816')
ink.rounded_rectangle((12,1302,1587,1657),30,fill='#efeee7')
ink.rounded_rectangle((26,1316,1573,1643),22,outline='#58534d',width=4)
lettering((800,1504),'ASHEN',327,82,'#101215',4)
lettering((800,1831),'ASHEN 22·12',170,18,'#fff8ea',10)
lettering((2320,1476),'ASTRA',206,68,'#f0e2c6',10)
lettering((2220,1820),'6.3   V8',218,42,'#e5c084',4)
lettering((3440,1350),'05:52',230,16,'#ffc079',-1)
lettering((3440,1660),'048213',160,17,'#f7a453',-1)
lettering((3440,1920),'+8.5 °C',132,11,'#ffb160',-1)
for n in range(4):
 x=512+1024*n;y=2560
 ink.ellipse((x-508,y-508,x+508,y+508),fill='#101318')
 ink.ellipse((x-484,y-484,x+484,y+484),outline='#a59b85',width=2)
 end=[7,11,4,4][n]
 for j in range(end*5+1):
  a=-2.37+4.74*j/(end*5)
  def radial(r):return x+sin(a)*r,y-cos(a)*r
  red=(n==0 and j>=31) or (n==3 and j>=17) or (n==2 and j<=3)
  col='#fe4018' if red else '#f7f1e0'
  ink.line([radial(474),radial(407 if j%5==0 else 448)],col,10 if j%5==0 else 5)
  if not j%5:
   k=j//5
   s=str(k) if n==0 else str(k*20) if n==1 else (['E','','½','','F'] if n==2 else ['40','','80','','120'])[k]
   lettering(radial(332),s,85 if n!=1 else 68,1,col,10)
 lettering((x,y-144),['RPM × 1000','km/h','PETROL','°C'][n],39 if n<2 else 58,4)
 if n==1:
  ink.rounded_rectangle((x-179,y+161,x+179,y+249),8,fill='#3b2816',outline='#85644a',width=4)
  lettering((x,y+209),'8.5°C  048213  05:52',37,2,'#cd9e54',-1)

for i,s in enumerate(['ABS','OIL','(!)','P','SRS','12V','0','I','II','III']):
 x=3000+(i%3)*350;y=155+(i//3)*290
 lettering((x,y),s,108,5,'#fffbea',1)
# Black leader, one engraving per texture rectangle.
lettering((2048,3340),'IGNITION',378,131,'#fbf2df',7)
lettering((2048,3832),'FROM KEY TO COMBUSTION',94,34,'#c6c2b9',0)
canvas.save(root/'Print.png')
