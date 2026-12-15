#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
"""Representative and isolating profiles, all compiled by standard DTC -@."""
from pathlib import Path
import subprocess,sys,json,hashlib
out=Path(sys.argv[1]);out.mkdir(parents=True,exist_ok=True);result=[]
for kind in ['representative','phandle-dense','property-dense']:
 for count in [16,32,64,128,256,512]:
  devices=[]
  for i in range(count):
   extra=f'phandle=<{100+i}>;' if kind=='phandle-dense' else ''.join(f'diagnostic-{j}=<{j}>;' for j in range(24)) if kind=='property-dense' else ''
   devices.append(f'device@{i*256:x} {{ compatible="themis,peripheral"; reg=<{i*256} 256>; status="okay"; clocks=<&clk>; interrupts=<{i} 4>; {extra} }};')
  text='/dts-v1/;\n/ { #address-cells=<1>; #size-cells=<1>; clk: clock { #clock-cells=<0>; }; pic: pic { interrupt-controller; #interrupt-cells=<2>; #address-cells=<0>; }; soc { compatible="simple-bus"; #address-cells=<1>; #size-cells=<1>; ranges=<0 0x40000000 0x20000>; interrupt-parent=<&pic>;'+''.join(devices)+'}; };\n'
  stem=f'{kind}-{count}';source=out/(stem+'.dts');blob=out/(stem+'.dtb');source.write_text(text)
  subprocess.run(['dtc','-@','-q','-I','dts','-O','dtb','-o',str(blob),str(source)],check=True)
  result.append({'case':stem,'kind':kind,'peripherals':count,'bytes':blob.stat().st_size,'sha256':hashlib.sha256(blob.read_bytes()).hexdigest()})
(out/'manifest.json').write_text(json.dumps(result,indent=2)+'\n')
