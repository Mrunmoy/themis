# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
import json,pathlib,struct,subprocess,sys,tempfile
bench,fixture=sys.argv[1:]
def check(path,budget):return json.loads(subprocess.check_output([bench,str(path),str(budget)],text=True,timeout=5))['status']
with tempfile.TemporaryDirectory() as tmp:
 for n in (1024,1048576,8388608):
  body=struct.pack('>I',1)+b'a'*n;end=56+len(body)
  blob=struct.pack('>10I',0xd00dfeed,end,56,end,40,17,16,0,0,len(body))+bytes(16)+body
  p=pathlib.Path(tmp)/'bad.dtb';p.write_bytes(blob)
  assert check(p,20)=='resource_limit' # exhaustion precedes missing terminator
 low,high=0,67108864
 assert check(fixture,high)=='ok'
 while low+1<high:
  middle=(low+high)//2
  status=check(fixture,middle)
  assert status in ('ok','resource_limit'),status
  if status=='ok':high=middle
  else:low=middle
 assert check(fixture,low)=='resource_limit' and check(fixture,high)=='ok'
 print('Work-budget boundary and long unterminated names PASS; minimum fixture budget',high)
