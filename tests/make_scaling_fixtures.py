#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
"""Bounded SoC-shaped hardware benchmarks; synthetic, not complete board descriptions."""
import pathlib,subprocess,sys
out=pathlib.Path(sys.argv[1]);out.mkdir(parents=True,exist_ok=True)
for count in [16,64,128]:
 devices=''.join(f'device@{i*256:x} {{ compatible="themis,peripheral"; reg=<{i*256} 256>; status="okay"; clocks=<&clk>; interrupts=<{i} 4>; }};' for i in range(count))
 source=out/f'scale{count}.dts';target=out/f'scale{count}.dtb'
 source.write_text('/dts-v1/;\n/ { #address-cells=<1>; #size-cells=<1>; clk: clock { #clock-cells=<0>; }; pic: pic { interrupt-controller; #interrupt-cells=<2>; #address-cells=<0>; }; soc { compatible="simple-bus"; #address-cells=<1>; #size-cells=<1>; ranges=<0 0x40000000 0x10000>; interrupt-parent=<&pic>;'+devices+'}; };\n')
 subprocess.run([sys.argv[2] if len(sys.argv)>2 else 'dtc','-@','-I','dts','-O','dtb','-o',str(target),str(source)],check=True)
 print(f'{count} peripherals: {target.stat().st_size} bytes')
