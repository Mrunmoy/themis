#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
"""Capture local qualified inputs and toolchain/profile provenance (not pass synthesis)."""
import pathlib,json,hashlib,subprocess
root=pathlib.Path(__file__).resolve().parents[1]
def digest(p):return hashlib.sha256(p.read_bytes()).hexdigest()
profiles=['f207','f407-soft','f407-hard','h743-soft','h743-hard','pynq-soft','pynq-hard','zed-soft']
evidence={}
for name in profiles:
 b=root/'build'/name;elf=b/'consumer/qualification';library=b/'libthemis.a'
 size=subprocess.check_output(['arm-none-eabi-size',str(elf)],text=True).splitlines()[-1].split()
 libsize=subprocess.check_output(['arm-none-eabi-size',str(library)],text=True).splitlines()[-1].split()
 unresolved=subprocess.check_output(['arm-none-eabi-nm','-u',str(elf)],text=True)
 if unresolved:raise SystemExit('Unresolved standalone symbols: '+name)
 evidence[name]={'text':int(size[0]),'data':int(size[1]),'bss_including_16KiB_stack':int(size[2]),'core_text':int(libsize[0]),'core_data':int(libsize[1]),'core_bss':int(libsize[2]),'elf_sha256':digest(elf),'board_dtb_sha256':digest(b/'board.dtb'),'fixture_dtb_sha256':digest(b/'fixture.dtb'),'review_dtb_sha256':digest(b/'review.dtb'),'extents_dtb_sha256':digest(b/'extents.dtb'),'metadata_dtb_sha256':digest(b/'metadata.dtb'),'scaling_dtb_sha256':{str(n):digest(root/f'build/scaling/scale{n}.dtb') for n in [16,64,128]},'unresolved_symbols':[]}
(root/'evidence/cross-profiles.json').write_text(json.dumps(evidence,indent=2)+'\n')
inputs={str(p.relative_to(root)):digest(p) for directory in ['include','src','tests/hardware','examples/boards'] for p in sorted((root/directory).rglob('*')) if p.is_file() and '__pycache__' not in str(p)}
inputs['tests/fixture.dts']=digest(root/'tests/fixture.dts')
for name in ['review.dts','extents.dts','extent_checks.hpp','metadata.dts','metadata_checks.hpp','make_scaling_fixtures.py']:
 inputs['tests/'+name]=digest(root/'tests'/name)
for name in ['run_m.py','run_a.py','cross.py','decode_report.py']:
 inputs['scripts/'+name]=digest(root/'scripts'/name)
(root/'evidence/qualification-inputs.json').write_text(json.dumps(inputs,indent=2)+'\n')
tools={name:subprocess.check_output([name,'--version'],text=True).splitlines()[0] for name in ['arm-none-eabi-g++','g++','clang++','cmake','dtc']}
(root/'evidence/toolchains.json').write_text(json.dumps(tools,indent=2)+'\n')
