#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
from pathlib import Path
import subprocess,json,hashlib
root=Path(__file__).resolve().parents[2];exp=root/'experiments/workspace';out=root/'build/workspace';gen=out/'generated';hw=exp/'hardware'
def run(args):subprocess.run([str(x) for x in args],check=True)
gen.mkdir(parents=True,exist_ok=True)
run(['g++','-std=c++20','-O2','-I'+str(root/'include'),root/'src/device_tree.cpp',root/'tools/inspect.cpp','-o',out/'inspect'])
run(['dtc','-I','dts','-O','dtb','-o',out/'fixture.dtb',root/'tests/fixture.dts'])
run(['python3',root/'tools/themis.py','embed',out/'fixture.dtb','-o',gen/'fixture.hpp','--symbol','fixture_dtb','--inspector',out/'inspect'])
profiles={'f207':('cortex-m3','m','f4',0x20000000),'f407-soft':('cortex-m4','m','f4',0x20000000),'h743-soft':('cortex-m7','m','h7',0x24000000),'pynq-soft':('cortex-a9','a','a9',0x10000000),'zed-soft':('cortex-a9','a','a9',0x10000000)}
for name,(cpu,arch,env,base) in profiles.items():
 b=out/name;b.mkdir(exist_ok=True)
 flags=['-std=c++20','-Os',f'-mcpu={cpu}','-mfloat-abi=soft','-marm' if arch=='a' else '-mthumb','-ffreestanding','-fno-exceptions','-fno-rtti','-fno-unwind-tables','-fno-asynchronous-unwind-tables','-ffunction-sections','-fdata-sections','-fno-stack-protector','-fno-builtin','-fstack-usage','-I'+str(root/'include'),'-I'+str(gen),'-I'+str(exp)]
 sources=[root/'src/device_tree.cpp',hw/'firmware.cpp',root/f'experiments/validation/hardware/timer_{arch}.cpp',root/f'experiments/validation/hardware/env_{env}.cpp',root/f'experiments/validation/hardware/switch_{arch}.S',root/'tests/hardware/libc.cpp',root/f'tests/hardware/cortex_{arch}.S']
 objects=[]
 for i,source in enumerate(sources):
  obj=b/f'{i}.o';run(['arm-none-eabi-g++',*flags,'-c',source,'-o',obj]);objects.append(obj)
 (b/'ram.ld').write_text(f'''ENTRY(entry)
MEMORY {{ RAM (rwx) : ORIGIN = {base:#x}, LENGTH = 128K }}
SECTIONS {{
 .text : {{ KEEP(*(.vectors)) KEEP(*(.text.entry)) *(.text*) *(.rodata*) }} > RAM
 .data : {{ *(.data*) }} > RAM
 .bss (NOLOAD) : {{ . = ALIGN(8); bss_start = .; *(.bss*) *(COMMON) . = ALIGN(8); bss_end = .; }} > RAM
 .stack (NOLOAD) : {{ . = ALIGN(8); stack_bottom = .; . += 8K; stack_top = .; }} > RAM
 /DISCARD/ : {{ *(.ARM.exidx*) *(.ARM.extab*) *(.eh_frame*) }}
}}
''')
 elf=b/'qualification';run(['arm-none-eabi-g++',*flags,*objects,'-nostdlib','-Wl,--gc-sections','-T'+str(b/'ram.ld'),'-Wl,-Map='+str(b/'qualification.map'),'-lgcc','-o',elf]);run(['arm-none-eabi-size',elf])
 symbols=subprocess.check_output(['arm-none-eabi-nm','-n',str(elf)],text=True)
 wanted={x.split()[-1]:int(x.split()[0],16) for x in symbols.splitlines() if len(x.split())==3 and x.split()[-1] in ['entry','report','input_blob','input_size','device_count','command_word','ready_word','stack_top','stack_bottom']}
 assert wanted['stack_top']<=base+128*1024
 wanted.update(profile=name,cpu=cpu,base=base,flags=flags,elf_sha256=hashlib.sha256(elf.read_bytes()).hexdigest())
 (b/'image.json').write_text(json.dumps(wanted,indent=2)+'\n')
