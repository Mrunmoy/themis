# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
"""Independent binary DTBs: duplicate and mixed-error precedence, not DTC filtering."""
import pathlib,struct,subprocess,sys,tempfile
u=lambda *v:struct.pack('>'+'I'*len(v),*v)
def node(s=''):
 b=u(1)+s.encode()+b'\0';return b+b'\0'*((-len(b))%4)
def prop(off,data=b''):
 b=u(3,len(data),off)+data;return b+b'\0'*((-len(b))%4)
def blob(s,strings=b''):
 return u(0xd00dfeed,56+len(s)+len(strings),56,56+len(s),40,17,16,0,len(strings),len(s))+bytes(16)+s+strings
cases=[]
def case(name,s,strings,status):cases.append((name,blob(s,strings),status))
case('root-only',node()+u(2,9),b'','ok')
case('valid',node()+node('a')+prop(0)+u(2,2,9),b'foo\0','ok')
case('sibling',node()+node('a')+u(2)+node('a')+u(2,2,9),b'','duplicate')
case('property',node()+prop(0)+prop(0)+u(2,9),b'foo\0','duplicate')
case('same-text-different-string-offset',node()+prop(0)+prop(4)+u(2,9),b'foo\0foo\0','duplicate')
case('same-name-different-parent',node()+node('a')+node('x')+u(2,2)+node('b')+node('x')+u(2,2,2,9),b'','ok')
strings=b'phandle\0linux,phandle\0compatible\0'
for values,status in [((5,5),'ok'),((5,6),'malformed'),((0,5),'malformed')]:
 case('alias-'+str(values),node()+prop(0,u(values[0]))+prop(8,u(values[1]))+u(2,9),strings,status)
case('duplicate-phandle',node()+node('a')+prop(0,u(5))+u(2)+node('b')+prop(0,u(5))+u(2,2,9),strings,'duplicate')
case('cross-duplicate-before-alias-mismatch',node()+node('a')+prop(0,u(5))+u(2)+node('b')+prop(0,u(6))+prop(8,u(5))+u(2,2,9),strings,'duplicate')
case('duplicate-property-before-malformed-value',node()+prop(0,u(5))+prop(0,b'')+u(2,9),strings,'duplicate')
case('duplicate-before-structural-error',node()+prop(0,u(5))+prop(0,u(5))+u(0),strings,'duplicate')
case('duplicate-before-semantic-error',node()+prop(0,u(5))+prop(0,u(5))+prop(22,b'bad')+u(2,9),strings,'duplicate')
case('semantic-before-duplicate',node()+prop(22,b'bad')+prop(0,u(5))+prop(0,u(5))+u(2,9),strings,'malformed')
case('sibling-before-truncation',node()+node('a')+u(2)+node('a')+u(2),b'','duplicate')
case('phandle-before-malformed-name',node()+node('a')+prop(0,u(5))+u(2)+node('b')+prop(0,u(5))+u(2)+node('1bad')+u(2,2,9),strings,'duplicate')
case('nonidentical-prefix-names',node()+node('a')+u(2)+node('ab')+u(2,2,9),b'','ok')
case('property-after-child',node()+node('a')+u(2)+prop(0)+u(2,9),b'foo\0','malformed')
# Many exact keys, reverse order, long common prefixes, and late duplicates.
names=[('property-%04d'%i).encode()+b'\0' for i in range(1024)]
strings=b''.join(names);offsets=[];off=0
for name in names:offsets.append(off);off+=len(name)
body=b''.join(prop(off) for off in reversed(offsets))
case('1024-properties',node()+body+u(2,9),strings,'ok')
case('1024-properties-late-duplicate',node()+body+prop(offsets[-1])+u(2,9),strings,'duplicate')
body=b''.join(node('device@'+'a'*256+('%04x'%i))+u(2) for i in reversed(range(256)))
case('long-prefix-nodes',node()+body+u(2,9),b'','ok')
case('long-prefix-late-duplicate',node()+body+node('device@'+'a'*256+'0000')+u(2,2,9),b'','duplicate')
body=b''.join(node('device@%x'%i)+prop(0,u(i+1))+u(2) for i in range(1024))
case('1024-phandles',node()+body+u(2,9),b'phandle\0','ok')
case('1024-phandles-late-duplicate',node()+body+node('last')+prop(0,u(1))+u(2,2,9),b'phandle\0','duplicate')
with tempfile.TemporaryDirectory() as d:
 for name,data,status in cases:
  p=pathlib.Path(d)/'case.dtb';p.write_bytes(data)
  r=subprocess.run([sys.argv[1],str(p),'--differential'],capture_output=True,text=True,timeout=15)
  assert r.returncode==(0 if status=='ok' else 1),(name,r.returncode,r.stderr)
  assert r.stdout.strip()==status,(name,r.stdout,r.stderr)
print(len(cases),'independent workspace differential cases PASS')
