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
img = inp.convert("RGB")
inp.close()

out = open("out.txt","w")

ps = [0];

ysize = int(img.size[1]/8)
print(ysize)
out.write("data = {\n")
scz = 0;
for k in range(img.size[0]):
 byte = 0;
 if(img.getpixel((k,img.size[1]-1))[0]>0):
  scz += 1
 else:
  if(scz>0):
   ps.append(k+1)
   scz = 0
 for l in range(ysize*8):
  r,g,b = img.getpixel((k,l))
  c = (r+g+b)//3
  byte = ( byte << 1 ) | int(c>0)
 #out.write("0x"+hex(byte)[2:].upper().zfill(ysize*2)+", ")
 out.write("0b"+bin(byte)[2:].upper().zfill(ysize*8)+", #"+str(k)+"\n")
out.write("\n};\n\n")

out.write("pos = {\n")
for byte in ps: out.write(str(byte)+", ")
out.write("\n};\n\n")
out.close()
img.close()