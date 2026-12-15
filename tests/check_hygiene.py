#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
"""Check staged/tracked source packaging boundaries; preserve legitimate attribution."""
import pathlib,subprocess,os,re
root=pathlib.Path(__file__).resolve().parents[1]
if (root/'.git').exists():
 files=subprocess.check_output(['git','-C',str(root),'ls-files','-z'],text=True).rstrip('\0').split('\0')
 mode='Git inventory'
else:
 # Installed/generated outputs may exist after testing an extracted archive.
 files=[]
 for directory, dirs, names in os.walk(root):
  rel=pathlib.Path(directory).relative_to(root)
  dirs[:]=[d for d in dirs if d not in ['.git','__pycache__'] and
           str(rel/d) not in ['build','dist','reference/vendor']]
  files.extend(str(rel/n) for n in names if not n.endswith('.pyc'))
 mode='source archive'

failures=[]
for name in files:
 p=root/name
 if not p.exists():continue
 if name.startswith(('build/','dist/','reference/vendor/')) or 'ram-backup' in name or p.name=='core':failures.append(name)
 if p.suffix in ['.cpp','.hpp','.py','.sh','.md','.txt','.log','.json','.yml','.cmake']:
  text=p.read_text()
  # Paths in this checker are patterns, not environment data.
  if name!='tests/check_hygiene.py' and (re.search(r'/home/[^/\s]+/|/tmp/themis-(review|work)',text) or '-----BEGIN PRIVATE KEY-----' in text):failures.append(name)
if failures:raise SystemExit('Hygiene failures: '+', '.join(failures))
print(f'{len(files)} {mode} paths checked; no generated build/private-key/local-checkout leakage')
