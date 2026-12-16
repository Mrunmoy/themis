#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
"""RAM-only A9 test restoring scratch RAM and restarting the existing image.
Uses initialized DDR and a scratch range bounded by stack_top at 0x10000000.
Restarts the verified pre-existing DDR image at 0x00100000 after the test.
No reset, storage, clock, native USB or peripheral-driver operation.
"""
from decode_report import decode
import hashlib
import argparse,pathlib,json,subprocess,struct
root=pathlib.Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser();p.add_argument('profile',choices=['pynq-soft','zed-soft']);p.add_argument('--openocd',default='openocd');p.add_argument('--output-dir',type=pathlib.Path);a=p.parse_args()
b=root/'build'/a.profile;m=json.loads((b/'image.json').read_text());out=a.output_dir or root/'evidence/hardware';out.mkdir(parents=True,exist_ok=True)
if m['base']!=0x10000000:raise SystemExit('Rebuild with approved scratch base 0x10000000')
serial,pid=('1234-tul','0x6010') if a.profile=='pynq-soft' else ('210248452198','0x6014')
elf_sha256=hashlib.sha256((b/'consumer/qualification').read_bytes()).hexdigest()
backup=b/'ram-backup.bin';result=out/(a.profile+'-report.bin')
if result.exists():result.unlink()
script=f'''adapter driver ftdi
ftdi vid_pid 0x0403 {pid}
ftdi channel 0
ftdi layout_init 0x0088 0x008b
adapter serial {serial}
source [find target/zynq_7000.cfg]
gdb_port {3340 if a.profile=="pynq-soft" else 3350}
tcl_port disabled
telnet_port disabled
init
targets zynq.cpu1
cortex_a smp off
cache auto 0
halt
targets zynq.cpu0
cortex_a smp off
cache auto 0
halt
wait_halt 3000
# Verify the pre-existing boot-vector format before touching scratch RAM.
set vector [lindex [read_memory 0x00100000 32 1] 0]
set boot [lindex [read_memory 0x00100020 32 1] 0]
if {{$vector != 0xe59ff018}} {{resume; targets zynq.cpu1; resume; error "Unexpected original boot vector"}}
set pmcr [arm mrc 15 0 9 12 0]
set enabled [arm mrc 15 0 9 12 1]
set count [arm mrc 15 0 9 13 0]
set sctlr [arm mrc 15 0 1 0 0]
arm mcr 15 0 1 0 0 [expr {{$sctlr & ~0x1807}}]
cache l1 i inval_all
set restored 0
set backed 0
set rc [catch {{
 dump_image {backup} {m['base']:#x} {m['stack_top']-m['base']}
 set backed 1
 load_image {b/'consumer/qualification'}
 reg cpsr 0x000000df
 resume {m['entry']:#x}
 set done 0
 for {{set tick 0}} {{$tick < 12}} {{incr tick}} {{
  sleep 5000
  halt
  wait_halt 3000
  if {{[lindex [read_memory {m['report']:#x} 32 1] 0] == 0x54484d53}} {{set done 1; break}}
  if {{$tick < 11}} {{resume}}
 }}
 if {{!$done}} {{error "Qualification deadline exceeded"}}
 dump_image {result} {m['report']:#x} {m['report_bytes']}
 echo REPORT
 echo [read_memory {m['report']:#x} 32 11]
}} err]
if {{$backed}} {{ set restored [catch {{load_image {backup} {m['base']:#x} bin}} restore_err]; echo $restore_err }}
arm mcr 15 0 9 12 2 0xffffffff
arm mcr 15 0 9 13 0 $count
arm mcr 15 0 9 12 0 $pmcr
arm mcr 15 0 9 12 1 $enabled
# Restart the verified pre-existing DDR boot vector; its own startup restores
# its MMU, caches and runtime. No image/flash/storage is replaced.
reg cpsr 0x000001d3
reg pc $boot
resume
targets zynq.cpu1
resume
if {{$rc}} {{echo $err}}
if {{!$rc && !$restored}} {{echo CLEANUP_OK}}
shutdown
'''
(b/'run.cfg').write_text(script)
r=subprocess.run([a.openocd,'-f',str(b/'run.cfg')],stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,timeout=150)
log='LOADED_ELF_SHA256 '+elf_sha256+'\n'+r.stdout
(out/(a.profile+'.log')).write_text(log);print(log)
if r.returncode or not result.exists() or 'CLEANUP_OK' not in r.stdout:raise SystemExit('Qualification failed; inspect cleanup')
data=decode(result.read_bytes());data.update(loaded_elf_sha256=elf_sha256,profile=a.profile,probe=serial);(out/(a.profile+'.json')).write_text(json.dumps(data,indent=2)+'\n');print(json.dumps(data))
if data['magic']!=0x54484d53 or data['failures'] or not data['parse_cycles'] or not data['query_cycles']:raise SystemExit('Qualification report failed')
