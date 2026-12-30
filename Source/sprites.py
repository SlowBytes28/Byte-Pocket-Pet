from PIL import Image,ImageDraw
from pathlib import Path
def sprite(young=False,blink=False,form=0,pose="neutral"):
 im=Image.new('L',(28,28),255);d=ImageDraw.Draw(im)
 if not young:
  d.line([(2,12),(2,8),(4,5),(7,3),(10,2),(17,2),(20,3),(23,5),(25,8),(25,12)],fill=0,width=3)
  d.line([(3,9),(4,6),(7,4),(10,3),(17,3),(20,4),(23,6),(24,9)],fill=85)
 d.polygon([(8,15),(19,15),(22,18),(22,21),(24,22),(24,25),(21,26),(18,25),(9,25),(6,26),(3,25),(3,22),(6,20),(5,18)],fill=85,outline=0)
 d.polygon([(7,19),(5,21),(3,21),(1,23),(1,25),(3,27),(6,27),(9,24),(9,21)],fill=170,outline=0)
 d.polygon([(20,19),(22,21),(24,21),(26,23),(26,25),(24,27),(21,27),(18,24),(18,21)],fill=170,outline=0)
 d.rectangle((4,24,5,25),fill=255);d.rectangle((22,24,23,25),fill=255)
 # Deliberate foot changes preserve the original face and overall body.
 if pose in ("step_l","step_r","hop"):
  if pose in ("step_l","hop"):
   d.rectangle((0,21,8,27),fill=255)
   d.polygon([(7,19),(5,20),(3,20),(2,21),(2,23),(4,25),(7,25),(9,23),(9,20)],fill=170,outline=0)
   d.rectangle((4,22,5,23),fill=255)
  if pose in ("step_r","hop"):
   d.rectangle((19,21,27,27),fill=255)
   d.polygon([(20,19),(22,20),(24,20),(25,21),(25,23),(23,25),(20,25),(18,23),(18,20)],fill=170,outline=0)
   d.rectangle((22,22,23,23),fill=255)
 d.polygon([(10,15),(17,15),(20,18),(20,23),(18,25),(9,25),(7,23),(7,19)],fill=255,outline=0)
 d.polygon([(4,10),(4,8),(6,5),(9,5),(11,7),(12,9),(15,9),(16,7),(18,5),(21,5),(23,8),(23,10),(25,12),(25,15),(23,17),(20,18),(8,18),(4,17),(2,15),(2,12)],fill=170,outline=0)
 d.polygon([(4,13),(6,12),(8,13),(8,15),(7,16),(5,16),(4,15)],fill=255)
 d.polygon([(23,13),(21,12),(19,13),(19,15),(20,16),(22,16),(23,15)],fill=255)
 for x in (8,19):
  if blink or pose in ("blink","sleep"):d.line((x-2,10,x+1,10),fill=0)
  elif pose in ("happy","praise"):d.line([(x-2,10),(x-1,9),(x,9),(x+1,10)],fill=0)
  elif pose=="sad":d.line([(x-2,8),(x-1,9),(x,10),(x+1,10)],fill=0)
  elif pose=="sick":d.line([(x-2,8),(x+1,11)],fill=0);d.line([(x+1,8),(x-2,11)],fill=0)
  elif pose=="tired":d.rectangle((x-2,10,x+1,11),fill=0)
  else:d.rounded_rectangle((x-2,8,x+1,11),1,fill=0);d.point((x-1,8),fill=255)
 if pose in ("hungry","eat"):
  d.ellipse((12,12,15,15),fill=0);d.line((13,14,14,14),fill=255)
 elif pose in ("sad","sick","tired"):
  d.line([(12,14),(13,13),(14,13),(15,14)],fill=0)
 else:
  d.line((12,11,12,12),fill=0);d.line((15,11,15,12),fill=0);d.line((13,13,14,13),fill=0)
 d.line((10,17,17,17),fill=255,width=2)
 if pose=="sick":d.line([(23,13),(24,14),(23,16)],fill=85)
 if pose=="praise":d.point((13,11),fill=255)
 if not young:
  for x in (1,24):
   d.rounded_rectangle((x,10,x+3,15),1,fill=85,outline=0);d.point((x+1,12),fill=255)
  d.polygon([(6,18),(9,18),(11,20),(10,22),(7,22),(6,21)],fill=170,outline=0)
  d.polygon([(21,18),(18,18),(16,20),(17,22),(20,22),(21,21)],fill=170,outline=0)
  d.line((11,24,16,24),fill=85)
  if form==1:d.line((10,18,17,18),fill=85)
  if form==2:d.rectangle((11,19,16,20),fill=170)
  if form==3:d.line((8,23,19,23),fill=85)
 else:
  d.line([(24,20),(26,19),(27,16)],fill=85,width=2)
  d.rectangle((8,20,10,21),fill=170,outline=0);d.rectangle((17,20,19,21),fill=170,outline=0)
 return im
def larva(stage,tail=0,eyes="neutral"):
 im=Image.new('L',(24,24),255);d=ImageDraw.Draw(im)
 if stage==0:
  for x,y in ((6,5),(11,3),(15,7),(7,12),(14,14)):
   d.ellipse((x,y,x+6,y+6),fill=170,outline=0);d.rectangle((x+2,y+2,x+3,y+3),fill=0)
 else:
  d.ellipse((4,6,14,16),fill=170,outline=0)
  d.polygon([(12,13),(17,12),(20,7 if tail==0 else 15),(22,11 if tail==0 else 19),(18,17),(14,17),(12,14)],fill=85,outline=0)
  if eyes=="sleep":d.line((5,9,8,9),fill=0)
  elif eyes=="happy":d.line([(5,9),(6,8),(7,9)],fill=0)
  elif eyes=="sick":d.line((5,8,8,11),fill=0);d.line((8,8,5,11),fill=0)
  else:d.rectangle((6,8,7,9),fill=0);d.point((6,8),fill=255)
  if eyes=="eat":d.ellipse((5,12,8,14),fill=0)
  else:d.line((5,12,7,12),fill=0)
  if stage==2:d.line([(11,15),(9,19),(6,19)],fill=0,width=2);d.line([(14,15),(16,19),(19,19)],fill=0,width=2)
 return im.resize((28,28),Image.Resampling.NEAREST)
POSES=["neutral","blink","step_l","step_r","hop","happy","hungry","sad","sick","tired","sleep","eat","praise"]
ims=[larva(0)]
# two tail positions, 5 expressions, each for legless and legged tadpoles.
for stage in (1,2):
 for eyes in ("neutral","sleep","happy","sick","eat"):
  for tail in (0,1):ims.append(larva(stage,tail,eyes))
for young,form in [(True,0),(False,0),(False,1),(False,2),(False,3)]:
 for pose in POSES:ims.append(sprite(young=young,form=form,pose=pose))
with open(Path(__file__).parent/'byte_sprites.h','w') as f:
 f.write('/* SPDX-License-Identifier: GPL-2.0-or-later. 2-bit packed original pixel art. */\n')
 for n,v in enumerate(POSES):f.write(f'#define POSE_{v.upper()} {n}\n')
 f.write(f'#define POSE_COUNT {len(POSES)}\n#define FROG_BASE 21\n')
 f.write('static const unsigned char byte_sprites[][196] = {\n')
 for im in ims:
  vals=[(255-im.getpixel((x,y)))//85 for y in range(28) for x in range(28)]
  packed=[sum(vals[i+j]<<(j*2) for j in range(4)) for i in range(0,len(vals),4)]
  f.write('{'+','.join(str(x) for x in packed)+'},\n')
 f.write('};\n')
