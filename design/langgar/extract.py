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

out.write("{")
for l in range(img.size[1]):
 out.write("\n ")
 for k in range(img.size[0]):
  r,g,b = img.getpixel((k,l))
  c = (r+g+b)//3
  out.write("0x"+hex(c)[2:].upper().zfill(2)+", ")
out.write("\n}")

out.close()
img.close()