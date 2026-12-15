# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
"""Small handcrafted structural fixtures independent of DTC's encoder."""
import struct,subprocess,pathlib,tempfile,sys
u=lambda *v:struct.pack('>'+len(v)*'I',*v)
def node(name=''):return u(1)+(name.encode()+b'\0').ljust((len(name)+4)//4*4,b'\0')
def prop(offset,value):return u(3,len(value),offset)+value+b'\0'*((-len(value))%4)
def blob(body,strings=b'',version=17,last=16):
 offset=56+len(body)
 return u(0xd00dfeed,offset+len(strings),56,offset,40,version,last,0,len(strings),len(body))+bytes(16)+body+strings
cases=[
 (blob(node()+u(2,9)),True),
 (blob(u(4)+node()+u(4,2,4,9)),True),
 (blob(node()+u(2,9),version=18,last=17),True),
 (blob(node()+u(2,9),version=16),False),
 (blob(node('root')+u(2,9)),False),
 (blob(node()+u(2,9,4)),False),
 (blob(node()+u(9)),False),
 (blob(node()+u(2,2,9)),False),
 (blob(node()+node('x')+u(2)+node('x')+u(2,2,9)),False),
 (blob(node()+prop(0,b'')+prop(0,b'')+u(2,9),b'flag\0'),False),
 (blob(node()+node('x')+u(2)+prop(0,b'')+u(2,9),b'flag\0'),False),
 (blob(node()+prop(0,b'')+u(2,9),b'compatible\0'),False),
 (blob(node()+prop(0,b'x\0\0')+u(2,9),b'compatible\0'),False),
 (blob(node()+prop(0,b'x\0y')+u(2,9),b'compatible\0'),False),
 (blob(node()+prop(0,u(5))+prop(8,u(5))+u(2,9),b'phandle\0linux,phandle\0'),True),
 (blob(node()+prop(0,u(5))+prop(8,u(6))+u(2,9),b'phandle\0linux,phandle\0'),False),
 (blob(node()+u(2,9),b'unterminated'),False),
 (blob(node()+b''.join(node('n') for _ in range(63))+u(*([2]*64),9)),True),
 (blob(node()+b''.join(node('n') for _ in range(64))+u(*([2]*65),9)),False),
]
for name in ['__symbols__', '__fixups__', '__local_fixups__']:
 cases.append((blob(node()+node(name)+u(2,2,9)),True))
 cases.append((blob(node()+node('bus')+node(name)+u(2,2,2,9)),False))
 cases.append((blob(node()+node(name+'@0')+u(2,2,9)),False))
for name in ['_private', '__unknown__', '__Symbols__', '1digit', '-device']:
 cases.append((blob(node()+node(name)+u(2,2,9)),False))
with tempfile.TemporaryDirectory() as tmp:
 p=pathlib.Path(tmp)/'case.dtb'
 for i,(data,valid) in enumerate(cases):
  p.write_bytes(data);r=subprocess.run([sys.argv[1],str(p),'--validate'],capture_output=True,timeout=5)
  assert b'Sanitizer' not in r.stderr and b'runtime error:' not in r.stderr,(i,r.stderr)
  assert (r.returncode==0)==valid and r.returncode in (0,1),(i,r.returncode,r.stderr)
print(f'{len(cases)} independent structural cases PASS')
