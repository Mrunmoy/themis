# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
"""Host mutations exercise only our locally built parser; no external target."""
import pathlib,struct,subprocess,sys,tempfile
inspector,fixture=sys.argv[1:]
original=pathlib.Path(fixture).read_bytes()
def u32(b,p):return struct.unpack_from('>I',b,p)[0]
def put(b,p,v):struct.pack_into('>I',b,p,v)
passed=0
with tempfile.TemporaryDirectory() as td:
 def check(b,valid=False):
  global passed
  p=pathlib.Path(td)/'case.dtb';p.write_bytes(b)
  r=subprocess.run([inspector,str(p),'--validate'],capture_output=True,timeout=5)
  if r.returncode not in (0,1) or b'Sanitizer' in r.stderr or b'runtime error:' in r.stderr:raise AssertionError((r.returncode,r.stderr))
  if (r.returncode==0)!=valid:raise AssertionError((r.returncode,r.stderr.decode(),bytes(b).hex()[:80]))
  passed+=1
 check(original,True)
 for pos,value in [(0,0),(4,39),(4,len(original)+1),(8,0xffffffff),(8,41),(12,0xfffffff0),(16,41),(20,16),(24,18),(32,0xffffffff),(36,0xfffffffc)]:
  b=bytearray(original);put(b,pos,value);check(b)
 b=bytearray(original);put(b,20,18);put(b,24,17);check(b,True)
 structure=u32(original,8);strings=u32(original,12);length=u32(original,36)
 for value in [0,2,3,9,0xffffffff]:
  b=bytearray(original);put(b,structure,value);check(b)
 b=bytearray(original);put(b,structure+length-4,4);check(b)
 b=bytearray(original);b[structure+5]=1;check(b) # root-name padding
 b=bytearray(original);put(b,12,structure);check(b)
 b=bytearray(original);put(b,16,structure);check(b)
 # Walk fixture tokens, mutate every property length and string offset.
 pos=structure;properties=[];names=[]
 while pos<structure+length:
  kind=u32(original,pos);start=pos;pos+=4
  if kind==1:
   end=original.index(0,pos);names.append((pos,end));pos=(end+4)&~3
  elif kind==3:
   size=u32(original,pos);nameoff=u32(original,pos+4);pos+=8
   name=original[strings+nameoff:original.index(0,strings+nameoff)].decode()
   properties.append((start,pos,size,name));pos=(pos+size+3)&~3
  elif kind==9:break
 for start,data,size,name in properties:
  for field in (start+4,start+8):
   b=bytearray(original);put(b,field,0xffffffff);check(b)
  if name in ('compatible','model','status'):
   b=bytearray(original);b[data+size-1]=65;check(b)
  if name=='phandle':
   for v in (0,0xffffffff):
    b=bytearray(original);put(b,data,v);check(b)
 ph=[p for p in properties if p[3]=='phandle']
 b=bytearray(original);put(b,ph[1][1],u32(original,ph[0][1]));check(b)
 for start,data,size,name in properties:
  if name.startswith('#') and name.endswith('-cells'):
   b=bytearray(original);put(b,start+4,0);check(b)
 # Random reproducible single-byte corruption: accepted mutations are allowed,
 # but every run must terminate normally, never crash.
 import random
 rng=random.Random(0x54484d)
 for i in range(200):
  b=bytearray(original);b[rng.randrange(len(b))]^=rng.randrange(1,256)
  p=pathlib.Path(td)/'random.dtb';p.write_bytes(b)
  r=subprocess.run([inspector,str(p),'--validate'],capture_output=True,timeout=3)
  assert r.returncode in (0,1) and b'Sanitizer' not in r.stderr and b'runtime error:' not in r.stderr,(i,r.returncode,r.stderr)
  passed+=1
print(f'{passed} malformed/compatibility/termination cases PASS')
