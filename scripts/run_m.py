#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
"""Explicitly selected lab probes; RAM backup/restore, no flash programming.
Requires exclusive probe ownership. Reset interrupts the existing firmware.
"""
from decode_report import decode
import hashlib
import argparse,json,pathlib,subprocess,struct
root=pathlib.Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser();p.add_argument('profile',choices=['f207','f407-soft','f407-hard','h743-soft','h743-hard']);p.add_argument('--openocd',default='openocd');p.add_argument('--scripts');p.add_argument('--run-timeout',type=int,default=60);p.add_argument('--output-dir',type=pathlib.Path);a=p.parse_args()
if not 5 <= a.run_timeout <= 300:raise SystemExit('Run timeout must be 5..300 seconds')
polls=(a.run_timeout+4)//5
b=root/'build'/a.profile;m=json.loads((b/'image.json').read_text());out=a.output_dir or root/'evidence/hardware';out.mkdir(parents=True,exist_ok=True)
board=a.profile.split('-')[0]
serial,interface,target,expected,idaddr={'f207':('69656876','jlink','stm32f2x',0x411,0xe0042000),'f407':('0552','cmsis-dap','stm32f4x',0x413,0xe0042000),'h743':('1029','cmsis-dap','stm32h7x',0x450,0x5c001000)}[board]
elf_sha256=hashlib.sha256((b/'consumer/qualification').read_bytes()).hexdigest()
backup=b/'ram-backup.bin';result=out/(a.profile+'-report.bin')
for path in [backup,result]:
 if path.exists():path.unlink()
reset_config = 'reset_config srst_only srst_nogate connect_assert_srst' if board == 'h743' else ''
initial_reset = 'reset halt' if board == 'h743' else ''
cleanup = 'reset halt; mww 0xe000edfc 0; resume' if board == 'h743' else 'reset run'
script=f'''gdb_port disabled
tcl_port disabled
telnet_port disabled
adapter speed 1000
{reset_config}
init
{initial_reset}
set ident [lindex [read_memory {idaddr:#x} 32 1] 0]
if {{[expr {{$ident & 0xfff}}] != {expected}}} {{ error "Unexpected MCU identity" }}
proc load_retry {{args}} {{
 for {{set attempt 0}} {{$attempt < 8}} {{incr attempt}} {{
  if {{![catch {{eval load_image $args}} message]}} {{ return $message }}
  echo "Retrying debug transfer"
  sleep 100
 }}
 error $message
}}
set restore_rc 0
set backed 0
set rc [catch {{
 halt
 wait_halt 3000
 dump_image {backup} {m['base']:#x} {m['stack_top']-m['base']}
 set backed 1
 reset halt
 adapter speed 100
 load_retry {b/'consumer/qualification'}
 mww 0xe000ed08 {m['base']:#x}
 mww 0xe000ed88 0x00f00000
 reg control 0
 reg xpsr 0x01000000
 resume {m['entry']:#x}
 set done 0
 for {{set tick 0}} {{$tick < {polls}}} {{incr tick}} {{
  sleep 5000
  halt
  wait_halt 3000
  if {{[lindex [read_memory {m['report']:#x} 32 1] 0] == 0x54484d53}} {{set done 1; break}}
  if {{$tick < {polls-1}}} {{resume}}
 }}
 if {{!$done}} {{error "Qualification deadline exceeded"}}
 dump_image {result} {m['report']:#x} {m['report_bytes']}
 echo REPORT
 echo [read_memory {m['report']:#x} 32 11]
}} err]
if {{$backed}} {{ set restore_rc [catch {{ load_retry {backup} {m['base']:#x} bin }} restore_err]; echo $restore_err }}
{cleanup}
if {{$rc}} {{ echo $err }}
if {{!$rc && !$restore_rc}} {{echo CLEANUP_OK}}
shutdown
'''
(b/'run.cfg').write_text(script)
command=[a.openocd,'-f',f'interface/{interface}.cfg','-c',f'adapter serial {serial}; transport select swd; adapter speed 1000','-f',f'target/{target}.cfg','-f',str(b/'run.cfg')]
if a.scripts: command[1:1]=['-s',a.scripts]
r=subprocess.run(command,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,timeout=a.run_timeout+120)
log='LOADED_ELF_SHA256 '+elf_sha256+'\n'+r.stdout
(out/(a.profile+'.log')).write_text(log);print(log)
if r.returncode or not result.exists() or 'CLEANUP_OK' not in r.stdout:raise SystemExit('Qualification failed; inspect cleanup in log')
data=decode(result.read_bytes());data.update(loaded_elf_sha256=elf_sha256,profile=a.profile,probe=serial,identity_expected=hex(expected));(out/(a.profile+'.json')).write_text(json.dumps(data,indent=2)+'\n');print(json.dumps(data))
if data['magic']!=0x54484d53 or data['failures'] or not data['parse_cycles'] or not data['query_cycles']:raise SystemExit('Qualification report failed')
