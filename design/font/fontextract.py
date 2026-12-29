import os, sys
from PIL import Image

i = os.getcwd()
if len(sys.argv)>1:
 i = os.path.join(sys.argv[1])
 print("inputfile : "+i)
else:
 i = os.path.join(input("inputfile: "))
infile  = i

inp = Image.open(infile)
img = inp.convert("L")
inp.close()

fontdata = []
fontpos = [0]
scanned = 0
height = (img.size[1]//8)*8;

for l in range(img.size[0]):
 if img.getpixel((l,img.size[1]-1)) > 0:
  scanned += 1
  v = 0
  for k in range(height):
   c = img.getpixel((l,height-1-k))
   v = v*4 + round(c/0x55)
  fontdata.append(v)
 else:
  if scanned > 0: # end of scanning
   fontpos.append(fontpos[-1]+scanned)
   scanned = 0
img.close()

out = open("out.txt","w")

out.write("fontdata[] = {\n    ")
for k in fontdata:
 out.write("0x"+hex(k)[2:].upper().zfill(8)+", ")
out.write("\n}")

out.write("fontpos[] = {\n    ")
for k in fontpos:
 out.write("0x"+hex(k)[2:].upper().zfill(4)+", ")
out.write("\n}")

out.close()