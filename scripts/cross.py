#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
"""Build and link independent installed-package consumers and RAM qualification images."""
import argparse, pathlib, subprocess, json
root=pathlib.Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser();p.add_argument('--profiles',nargs='+',default=['f207','f407-soft','f407-hard','h743-soft','h743-hard','pynq-soft','pynq-hard','zed-soft']);a=p.parse_args()
profiles={'f207':('cortex-m3','soft',None,0x20000000,'stm32f207'), 'f407-soft':('cortex-m4','soft',None,0x20000000,'stm32f407'),'f407-hard':('cortex-m4','hard','fpv4-sp-d16',0x20000000,'stm32f407'),'h743-soft':('cortex-m7','soft',None,0x24000000,'stm32h743'),'h743-hard':('cortex-m7','hard','fpv5-d16',0x24000000,'stm32h743'),'pynq-soft':('cortex-a9','soft',None,0x10000000,'pynq-z2'),'pynq-hard':('cortex-a9','hard','neon',0x10000000,'pynq-z2'),'zed-soft':('cortex-a9','soft',None,0x10000000,'zedboard')}
def run(args):subprocess.run([str(x) for x in args],check=True)
run(['python3',root/'tests/make_scaling_fixtures.py',root/'build/scaling'])
for profile in a.profiles:
 cpu,abi,fpu,base,board=profiles[profile];b=root/'build'/profile;prefix=b/'install';b.mkdir(parents=True,exist_ok=True)
 flags=[f'-mcpu={cpu}',f'-mfloat-abi={abi}','-marm' if cpu=='cortex-a9' else '-mthumb','-Os','-ffreestanding','-fno-exceptions','-fno-rtti','-fno-unwind-tables','-fno-asynchronous-unwind-tables','-ffunction-sections','-fdata-sections','-fno-stack-protector','-fno-builtin','-fstack-usage']
 if fpu:flags.append('-mfpu='+fpu)
 run(['cmake','-S',root,'-B',b,'-G','Ninja','-DCMAKE_TOOLCHAIN_FILE='+str(root/'cmake/arm-none-eabi.cmake'),'-DCMAKE_CXX_FLAGS='+' '.join(flags)])
 run(['cmake','--build',b]);run(['cmake','--install',b,'--prefix',prefix])
 # A separate CMake consumer resolves only the installed package.
 run(['cmake','-S',root/'tests/hardware','-B',b/'consumer','-G','Ninja','-DCMAKE_TOOLCHAIN_FILE='+str(root/'cmake/arm-none-eabi.cmake'),'-DCMAKE_PREFIX_PATH='+str(prefix),'-DCMAKE_CXX_FLAGS='+' '.join(flags),'-DCMAKE_ASM_FLAGS='+' '.join(flags),'-DARTIFACTS='+str(b),'-DARCH='+('a' if cpu=='cortex-a9' else 'm')])
 for source,symbol in [(root/'tests/fixture.dts','fixture'),(root/'examples/boards'/f'{board}.dts','board'),(root/'tests/extents.dts','extents')]:
  run(['python3',root/'tools/themis.py','compile',source,'-o',b/f'{symbol}.dtb','--inspector',root/'build/native/themis-inspect'])
  run(['python3',root/'tools/themis.py','embed',b/f'{symbol}.dtb','-o',b/f'{symbol}.hpp','--symbol',symbol+'_dtb','--inspector',root/'build/native/themis-inspect'])
 run(['dtc','-f','-Wno-interrupts_property','-I','dts','-O','dtb','-o',b/'review.dtb',root/'tests/review.dts'])
 run(['python3',root/'tools/themis.py','embed',b/'review.dtb','-o',b/'review.hpp','--symbol','review_dtb','--inspector',root/'build/native/themis-inspect'])
 run(['dtc','-@','-I','dts','-O','dtb','-o',b/'metadata.dtb',root/'tests/metadata.dts'])
 run(['python3',root/'tools/themis.py','embed',b/'metadata.dtb','-o',b/'metadata.hpp','--symbol','metadata_dtb','--inspector',root/'build/native/themis-inspect'])
 for count in [16,64,128]:
  run(['python3',root/'tools/themis.py','embed',root/f'build/scaling/scale{count}.dtb','-o',b/f'scale{count}.hpp','--symbol',f'scale{count}_dtb','--inspector',root/'build/native/themis-inspect'])
 (b/'ram.ld').write_text(f'''ENTRY(entry)
MEMORY {{ RAM (rwx) : ORIGIN = {base:#x}, LENGTH = 128K }}
SECTIONS {{
 .text : {{ KEEP(*(.vectors)) KEEP(*(.text.entry)) *(.text*) *(.rodata*) }} > RAM
 .data : {{ *(.data*) }} > RAM
 .bss (NOLOAD) : {{ . = ALIGN(8); bss_start = .; *(.bss*) *(COMMON) . = ALIGN(8); bss_end = .; }} > RAM
 .stack (NOLOAD) : {{ . = ALIGN(8); stack_bottom = .; . += 16K; stack_top = .; }} > RAM
 /DISCARD/ : {{ *(.ARM.exidx*) *(.ARM.extab*) *(.eh_frame*) }}
}}
''')
 run(['cmake','--build',b/'consumer'])
 elf=b/'consumer/qualification';run(['arm-none-eabi-size',elf]);run(['arm-none-eabi-objcopy','-O','binary',elf,b/'qualification.bin'])
 symbols=subprocess.check_output(['arm-none-eabi-nm','-n',str(elf)],text=True);(b/'symbols.txt').write_text(symbols)
 wanted={line.split()[-1]:int(line.split()[0],16) for line in symbols.splitlines() if len(line.split())==3 and line.split()[-1] in ['entry','report','stack_top','stack_bottom']}
 sized=subprocess.check_output(['arm-none-eabi-nm','-S',str(elf)],text=True)
 wanted['report_bytes']=next(int(line.split()[1],16) for line in sized.splitlines() if line.split()[-1]=='report')
 if wanted['stack_top'] > base + 128*1024:raise SystemExit('Qualification image exceeds approved RAM span')
 wanted.update(profile=profile,base=base,cpu=cpu,abi=abi);(b/'image.json').write_text(json.dumps(wanted,indent=2)+'\n')
