#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
"""Reproduce host investigations; requires g++ and DTC on PATH."""
import hashlib,json,pathlib,platform,subprocess
root=pathlib.Path(__file__).resolve().parents[2];out=root/'build/investigation';exp=root/'experiments/validation';results=exp/'results';results.mkdir(exist_ok=True)
def run(*args):return subprocess.run(list(map(str,args)),check=True,capture_output=True,text=True).stdout
run('python3',exp/'generate.py',out/'fixtures');run('python3',exp/'instrument.py',out/'generated')
compiler=run('g++','--version').splitlines()[0];rows=[]
for opt in ['O2','Os']:
 binary=out/('profile-'+opt)
 run('g++','-std=c++20','-'+opt,'-fno-exceptions','-fno-rtti','-I'+str(root/'include'),'-I'+str(exp),'-I'+str(out/'generated'),root/'src/device_tree.cpp',out/'generated/profile_tree.cpp',exp/'host.cpp','-o',binary)
 for fixture in json.loads((out/'fixtures/manifest.json').read_text()):
  row=json.loads(run(binary,out/'fixtures'/(fixture['case']+'.dtb'),fixture['peripherals']));row.update(case=fixture['case'],kind=fixture['kind'],optimisation=opt);rows.append(row)
(results/'host-profile.json').write_text(json.dumps(dict(compiler=compiler,machine=platform.machine(),measurement='steady_clock ns; median of five uninstrumented parses; separate diagnostic instrumented parse',results=rows),indent=2)+'\n')
run('g++','-std=c++20','-O2','-fno-exceptions','-fno-rtti','-I'+str(root/'include'),root/'src/device_tree.cpp',exp/'workspace.cpp','-o',out/'workspace');rows=[]
for fixture in json.loads((out/'fixtures/manifest.json').read_text()):rows.append(dict(fixture,**json.loads(run(out/'workspace',out/'fixtures'/(fixture['case']+'.dtb')))))
(results/'workspace.json').write_text(json.dumps(rows,indent=2)+'\n')
run('g++','-std=c++20','-O2','-I'+str(root/'include'),root/'src/device_tree.cpp',root/'tools/inspect.cpp','-o',out/'inspect');labels=out/'labels';labels.mkdir(exist_ok=True);rows=[]
for n in (31,32):
 for symbols in (False,True):
  stem=labels/f'label-{n}-{symbols}';source=stem.with_suffix('.dts');blob=stem.with_suffix('.dtb');source.write_text('/dts-v1/; / { '+'l'*n+': device { compatible="themis,test"; }; };\n')
  run('dtc',*(['-@'] if symbols else []),'-I','dts','-O','dtb','-o',blob,source)
  q=subprocess.run([str(out/'inspect'),str(blob),'--validate'],capture_output=True,text=True);assert q.returncode==(1 if n==32 and symbols else 0)
  rows.append(dict(label_characters=n,symbols=symbols,dtc_status=0,parser_status=q.returncode,result=(q.stdout+q.stderr).strip(),sha256=hashlib.sha256(blob.read_bytes()).hexdigest()))
(results/'labels.json').write_text(json.dumps(rows,indent=2)+'\n')
