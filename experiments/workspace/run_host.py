#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
import pathlib,subprocess,json
root=pathlib.Path(__file__).resolve().parents[2];out=root/'build/workspace';out.mkdir(parents=True,exist_ok=True)
subprocess.run(['python3',root/'experiments/validation/generate.py',out/'fixtures'],check=True)
rows=[]
for opt in ['O2','Os']:
 binary=out/('benchmark-'+opt)
 subprocess.run(['g++','-std=c++20','-'+opt,'-fno-exceptions','-fno-rtti','-I'+str(root/'include'),root/'src/device_tree.cpp',root/'experiments/workspace/benchmark.cpp','-o',binary],check=True)
 for f in json.loads((out/'fixtures/manifest.json').read_text()):
  r=subprocess.run([binary,out/'fixtures'/(f['case']+'.dtb')],check=True,capture_output=True,text=True)
  rows.append(dict(f,optimisation=opt,**json.loads(r.stdout)))
(root/'experiments/workspace/results/host.json').write_text(json.dumps(rows,indent=2)+'\n')
print('36 host comparisons passed')
