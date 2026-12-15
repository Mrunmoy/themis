#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
"""Bounded experimental RAM-only runner; dedicated output, existing restoration policy."""
import argparse,hashlib,json,pathlib,struct,subprocess,time
root=pathlib.Path(__file__).resolve().parents[2];out=root/'build/workspace';p=argparse.ArgumentParser();p.add_argument('profile');p.add_argument('--openocd',required=True);p.add_argument('--scripts');p.add_argument('--results-dir',type=pathlib.Path);a=p.parse_args()
b=out/a.profile;m=json.loads((b/'image.json').read_text());result=(a.results_dir or root/'experiments/workspace/results')/a.profile;result.mkdir(parents=True,exist_ok=True)
if list(result.glob('*.bin')):raise SystemExit('Existing raw evidence: choose a fresh --results-dir; refusing overwrite')
elf=b/'qualification';assert hashlib.sha256(elf.read_bytes()).hexdigest()==m['elf_sha256'];assert m['stack_top']<=m['base']+128*1024
backup=b/'ram-backup.bin';is_a=a.profile in ['pynq-soft','zed-soft']
serials={'f207':'69656876','f407-soft':'0552','h743-soft':'1029','pynq-soft':'1234-tul','zed-soft':'210248452198'};serial=serials[a.profile]
retry='''proc load_retry {args} {
 for {set attempt 0} {$attempt < 8} {incr attempt} {
  if {![catch {eval load_image $args} message]} {return $message}
  echo "Retrying debug transfer"
  sleep 100
 }
 error $message
}
'''
if is_a:
 pid='0x6010' if a.profile=='pynq-soft' else '0x6014'
 header=f'''adapter driver ftdi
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
set vector [lindex [read_memory 0x00100000 32 1] 0]
set boot [lindex [read_memory 0x00100020 32 1] 0]
if {{$vector != 0xe59ff018}} {{resume; targets zynq.cpu1; resume; error "Unexpected original boot vector"}}
set sctlr [arm mrc 15 0 1 0 0]
set gtctrl [lindex [read_memory 0xf8f00208 32 1] 0]
set gtlo [lindex [read_memory 0xf8f00200 32 1] 0]
set gthi [lindex [read_memory 0xf8f00204 32 1] 0]
arm mcr 15 0 1 0 0 [expr {{$sctlr & ~0x1807}}]
cache l1 i inval_all
'''
 setup=f'load_retry {elf}\n reg cpsr 0x000000df\n'
 cleanup='''if {![expr {$gtctrl & 1}]} {
 mww 0xf8f00208 0
 mww 0xf8f00204 $gthi
 mww 0xf8f00200 $gtlo
 mww 0xf8f00208 $gtctrl
}
reg cpsr 0x000001d3
reg pc $boot
resume
targets zynq.cpu1
resume
'''
 command=[a.openocd]
else:
 board=a.profile.split('-')[0];interface,target,idaddr,expected={'f207':('jlink','stm32f2x',0xe0042000,0x411),'f407':('cmsis-dap','stm32f4x',0xe0042000,0x413),'h743':('cmsis-dap','stm32h7x',0x5c001000,0x450)}[board]
 reset='reset_config srst_only srst_nogate connect_assert_srst' if board=='h743' else ''
 initial='reset halt' if board=='h743' else ''
 header=f'''gdb_port disabled
tcl_port disabled
telnet_port disabled
adapter speed 1000
{reset}
init
{initial}
set ident [lindex [read_memory {idaddr:#x} 32 1] 0]
if {{[expr {{$ident & 0xfff}}] != {expected}}} {{error "Unexpected MCU identity"}}
halt
wait_halt 3000
'''
 setup=f'''reset halt
 adapter speed 100
 load_retry {elf}
 mww 0xe000ed08 {m['base']:#x}
 mww 0xe000ed88 0x00f00000
 reg control 0
 reg xpsr 0x01000000
'''
 cleanup='reset halt; mww 0xe000edfc 0; resume\n' if board=='h743' else 'reset run\n'
 command=[a.openocd,'-f',f'interface/{interface}.cfg','-c',f'adapter serial {serial}; transport select swd; adapter speed 1000','-f',f'target/{target}.cfg']
 if a.scripts:command[1:1]=['-s',a.scripts]
script=header+retry+f'''set backed 0
set restore_rc 0
set rc [catch {{
 dump_image {backup} {m['base']:#x} {m['stack_top']-m['base']}
 set backed 1
 {setup}
 resume {m['entry']:#x}
 sleep 100
 halt
 wait_halt 3000
 if {{[lindex [read_memory {m['ready_word']:#x} 32 1] 0] != 0x52445931}} {{error "Experiment startup did not reach ready state"}}
'''
cases=[x for x in json.loads((out/'fixtures/manifest.json').read_text()) if x['bytes']<=76000]
for case in cases:
 n=case['peripherals'];stem=case['case'];blob=out/f'fixtures/{stem}.dtb';assert blob.stat().st_size<=76000
 script+=f''' echo CASE_START_{stem}
 load_retry {blob} {m['input_blob']:#x} bin
 mww {m['input_size']:#x} {blob.stat().st_size}
 mww {m['device_count']:#x} {n}
 mww {m['report']:#x} 0
 mww {m['command_word']:#x} {1 if stem=='representative-16' else 2}
 resume
 set done 0
 for {{set tick 0}} {{$tick < 96}} {{incr tick}} {{
  sleep 5000
  halt
  wait_halt 3000
  if {{[lindex [read_memory {m['report']:#x} 32 1] 0] == 0x49564e53}} {{set done 1; break}}
  if {{$tick < 95}} {{resume}}
 }}
 if {{!$done}} {{error "Experiment deadline exceeded at {stem}"}}
 dump_image {result/f'{stem}.bin'} {m['report']:#x} 1024
 echo CASE_DONE_{stem}
'''
script+='''} err]
if {$backed} {set restore_rc [catch {load_retry '''+str(backup)+f''' {m['base']:#x} bin'''+'''} restore_err]; echo $restore_err}
'''+cleanup+'''if {$rc} {echo $err}
if {!$rc && !$restore_rc} {echo CLEANUP_OK}
shutdown
'''
(b/'run.cfg').write_text(script);command+=['-f',str(b/'run.cfg')]
log=result/'runner.log'
with log.open('w') as stream:
 stream.write('LOADED_ELF_SHA256 '+m['elf_sha256']+'\n');stream.flush()
 try:r=subprocess.run(command,stdout=stream,stderr=subprocess.STDOUT,text=True,timeout=10800);returncode=r.returncode
 except subprocess.TimeoutExpired:returncode=124
text=log.read_text();items=[]
for case in cases:
 file=result/(case['case']+'.bin')
 if not file.exists():continue
 v=struct.unpack('<128Q',file.read_bytes());assert v[0]==0x49564e53
 items.append(dict(case,failures=v[1],workspace_words=v[4],workspace_bytes=v[4]*4,minimal_cycles=v[5],accelerated_cycles=v[6],sizing_cycles=v[7],minimal_stack_peak=v[8],accelerated_stack_peak=v[9],minimal_repetition_peaks=list(v[10:13]),accelerated_repetition_peaks=list(v[13:16]),alignment_errors=v[16],canary_errors=v[17],parse_errors=v[18],empty_callback_peak=v[19],environment_raw=list(v[20:36]),control_sp=v[36],test_stack_bottom=v[37],test_stack_top=v[38],short_workspace_status=v[40],work_limit_status=v[41],node_limit_status=v[42],bad_magic_status=v[43],truncated_status=v[44],repetition_cycles=list(v[48:54])))
summary=dict(profile=a.profile,probe=serial,elf_sha256=m['elf_sha256'],compiler_flags=m['flags'],returncode=returncode,cleanup_ok='CLEANUP_OK' in text,complete=len(items)==len(cases),results=items,not_run=[dict(x,reason='DTB exceeds approved 76000-byte input buffer within 128 KiB RAM footprint') for x in json.loads((out/'fixtures/manifest.json').read_text()) if x['bytes']>76000])
(result/'results.json').write_text(json.dumps(summary,indent=2)+'\n')
print(json.dumps(dict(profile=a.profile,cases=len(items),failures=sum(x['failures'] for x in items),cleanup=summary['cleanup_ok'],returncode=returncode)))
if returncode or not summary['cleanup_ok'] or not summary['complete'] or any(x['failures'] for x in items):raise SystemExit(1)
