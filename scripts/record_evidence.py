#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
"""Capture local qualified inputs and toolchain/profile provenance (not pass synthesis)."""
import pathlib,json,hashlib,subprocess,argparse
root=pathlib.Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser();p.add_argument('--output-dir',type=pathlib.Path);args=p.parse_args()
out=args.output_dir or root/'evidence';out.mkdir(parents=True,exist_ok=True)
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
(out/'cross-profiles.json').write_text(json.dumps(evidence,indent=2)+'\n')
inputs={str(p.relative_to(root)):digest(p) for directory in ['include','src','tests/hardware','examples/boards'] for p in sorted((root/directory).rglob('*')) if p.is_file() and '__pycache__' not in str(p)}
inputs['tests/fixture.dts']=digest(root/'tests/fixture.dts')
for name in ['review.dts','extents.dts','extent_checks.hpp','metadata.dts','metadata_checks.hpp','make_scaling_fixtures.py']:
 inputs['tests/'+name]=digest(root/'tests'/name)
for name in ['run_m.py','run_a.py','cross.py','decode_report.py']:
 inputs['scripts/'+name]=digest(root/'scripts'/name)
for directory in ['experiments/workspace/hardware','experiments/validation/hardware']:
 for p in sorted((root/directory).glob('*')):
  if p.is_file():inputs[str(p.relative_to(root))]=digest(p)
for name in ['CMakeLists.txt','tests/test_workspace.cpp','tests/test_workspace_cases.py','tests/fuzz.cpp','experiments/workspace/build_hardware.py','experiments/workspace/run_hardware.py','tests/test_duplicate_table.cpp','experiments/workspace/qualify_target.py','experiments/workspace/run_host.py','experiments/workspace/compare_baseline.py']:
 inputs[name]=digest(root/name)
(out/'qualification-inputs.json').write_text(json.dumps(inputs,indent=2)+'\n')
tools={name:subprocess.check_output([name,'--version'],text=True).splitlines()[0] for name in ['arm-none-eabi-g++','g++','clang++','cmake','dtc']}
(out/'toolchains.json').write_text(json.dumps(tools,indent=2)+'\n')
