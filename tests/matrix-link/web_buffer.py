#!/usr/bin/env python3
"""Compile the actual JWS RG88 encoder/decoder for 8-bit framebuffer regression."""
from pathlib import Path
import os, subprocess, tempfile
src=(Path(__file__).resolve().parents[2]/'server.h').read_text()
decoder=src[src.index('struct StreamDecoderV2 {'):src.index('static StreamDecoderV2 rxDecoder;')]
start=src.index('size_t encodeRLE_Raw(')
end=src.index('\nvoid pushWebDisplayUpdate(',start)
# Pick precisely the function brace span (lambdas included).
a=src.index('{',start); depth=0
for i in range(a,end):
 if src[i]=='{':depth+=1
 elif src[i]=='}':
  depth-=1
  if depth==0:break
encoder=src[start:i+1]
test=r'''
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <cassert>
#include <cstdlib>
#include <cstdio>
#include <random>
#include <vector>
using namespace std;
bool mono=true;
bool webMonoCanvas(){return mono;}
'''
test+=decoder+encoder+r'''
int main(){
 std::mt19937 rng(7);
 std::vector<uint8_t> gray(2048),rg(4096),out1(4120),out2(4120),decoded(4096);
 for(int k=0;k<128;k++){
  for(int i=0;i<2048;i++){gray[i]=k%3==0?uint8_t(i/32+k):k%3==1?uint8_t(rng()):uint8_t(k);rg[2*i]=rg[2*i+1]=gray[i];}
  mono=true;size_t a=encodeRLE_Raw(gray.data(),gray.size(),out1.data(),out1.size());
  mono=false;size_t b=encodeRLE_Raw(rg.data(),rg.size(),out2.data(),out2.size());
  assert(a&&a==b&&memcmp(out1.data(),out2.data(),a)==0);
  memset(decoded.data(),0,decoded.size());StreamDecoderV2 d;d.reset();
  for(size_t i=0;i<a;i+=37)d.feed(out1.data()+i,min<size_t>(37,a-i),decoded.data(),2048);
  assert(memcmp(decoded.data(),rg.data(),4096)==0);
 }
 puts("128 real RG88 mono/dual equivalence and chunked roundtrip tests passed");
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'test.cpp';p.write_text(test)
 exe=Path(d)/'test'
 subprocess.run(['g++','-std=c++17','-fsanitize=address,undefined',str(p),'-o',str(exe)],check=True)
 subprocess.run([str(exe)],check=True,env={**os.environ,'ASAN_OPTIONS':'detect_leaks=0'})
