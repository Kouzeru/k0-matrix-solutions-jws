import os, sys, math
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
img_width, img_height = img.size
data_size = int(2**(math.log2((-(-img_height//8)))//1))
data_size_bits = data_size*8
data_size_nibbles = data_size*2
inp.close()

out = open("out.txt","w")

out.write("{\n")
for l in range(img_width):
 out.write("  ")
 for k in range(img_height//data_size_bits):
  c = 0
  for m in range(data_size_bits):
   c += c + (img.getpixel((l,img_height-k-m-1))>16)
  out.write("0b"+bin(c)[2:].upper().zfill(data_size_bits)+", ")
  #out.write("0x"+hex(c)[2:].upper().zfill(data_size_nibbles)+", ")
 out.write("\n")
out.write("};")

out.close()
img.close()