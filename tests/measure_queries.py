#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
"""Reproducible synthetic SoC-shaped and adversarial scaling fixtures. Not board DTs."""
import pathlib,subprocess,json,sys,struct
bench,dtc,directory=sys.argv[1:];out=pathlib.Path(directory);out.mkdir(parents=True,exist_ok=True)
results=[]
def run(name,data,budgets=(67108864,)):
 path=out/(name+'.dtb');path.write_bytes(data)
 for budget in budgets:
  item=json.loads(subprocess.check_output([bench,str(path),str(budget)],text=True,timeout=30));item['case']=name;results.append(item)
def compile_case(name,text,budgets=(67108864,)):
 source=out/(name+'.dts');source.write_text('/dts-v1/;\n'+text)
 target=out/(name+'.dtb');subprocess.run([dtc,'-q','-I','dts','-O','dtb','-o',str(target),str(source)],check=True)
 run(name,target.read_bytes(),budgets)
for n in [64,256,1024]:
 devices=''.join(f'device@{i*256:x} {{ compatible="themis,peripheral"; reg=<{i*256} 256>; status="okay"; clocks=<&clk>; interrupts=<{i} 4>; }};' for i in range(n))
 compile_case(f'soc-{n}','/ { #address-cells=<1>; #size-cells=<1>; clk: clock { #clock-cells=<0>; }; pic: pic { interrupt-controller; #interrupt-cells=<2>; #address-cells=<0>; }; soc { compatible="simple-bus"; #address-cells=<1>; #size-cells=<1>; ranges; interrupt-parent=<&pic>;'+devices+'consumer { clocks=<&clk>; interrupts=<1 4>; }; }; };',(67108864,1073741824))
for n in [64,256,1024]:
 providers=''.join(f'p{i}: provider{i} {{ #clock-cells=<0>; interrupt-parent=<&p{(i+1)%n}>; }};' for i in range(n))
 refs=' '.join(f'&p{i}' for i in range(n))
 compile_case(f'references-cycle-{n}','/ { soc {'+providers+f'consumer {{ clocks=<{refs}>; interrupt-parent=<&p0>; interrupts=<1>; }}; }}; }};',(67108864,1073741824))
# Unterminated huge name: low work must reject before scanning its bytes.
for n in [1024,1048576,8388608]:
 body=struct.pack('>I',1)+b'a'*n;end=56+len(body)
 blob=struct.pack('>10I',0xd00dfeed,end,56,end,40,17,16,0,0,len(body))+bytes(16)+body
 run(f'unterminated-name-{n}',blob,(20,))
print(json.dumps(results,indent=2))
