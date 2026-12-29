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
#out.write("data = {\n")
out.write("const uint8_t font_xxx_data[] PROGMEM = {\n")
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
  r,g,b = img.getpixel((k,ysize*8-1-l))
  c = (r+g+b)//3
  byte = ( byte << 1 ) | int(c>0)
 #out.write("0x"+hex(byte)[2:].upper().zfill(ysize*2)+", // ")
 out.write("0b"+bin(byte)[2:].upper().zfill(ysize*8)+", // ")
 out.write((bin(byte)[2:].upper().zfill(ysize*8)).replace("0","..").replace("1","##")+"// #"+str(k))
 if(scz==0): out.write("\n")
 out.write("\n")
out.write("};\n\n")

out.write("const uint16_t font_xxx_pos[] PROGMEM = {\n")
for byte in ps: out.write(str(byte)+", ")
out.write("\n};\n")
out.write("""
struct font_1b8p font_xxx = {
  font_xxx_data,
  font_xxx_pos,
};
""")
out.close()
img.close()