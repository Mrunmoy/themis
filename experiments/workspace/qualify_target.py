#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
"""Run installed-package regressions, then isolated measurements on one approved target."""
import argparse,pathlib,subprocess
root=pathlib.Path(__file__).resolve().parents[2]
p=argparse.ArgumentParser();p.add_argument('profile');p.add_argument('--openocd',required=True);p.add_argument('--scripts');a=p.parse_args()
out=root/'experiments/workspace/results/package-hardware';out.mkdir(exist_ok=True)
runner='run_a.py' if a.profile in ['pynq-soft','zed-soft'] else 'run_m.py'
options=['--openocd',a.openocd]+(['--scripts',a.scripts] if a.scripts else [])
with (out/(a.profile+'-invocation.log')).open('w') as stream:
 r=subprocess.run(['python3',root/'scripts'/runner,a.profile,*options,'--output-dir',out]+(['--run-timeout','120'] if a.profile=='f407-soft' else []),stdout=stream,stderr=subprocess.STDOUT,timeout=300)
if r.returncode:raise SystemExit(r.returncode)
r=subprocess.run(['python3',root/'experiments/workspace/run_hardware.py',a.profile,*options],timeout=11000)
raise SystemExit(r.returncode)
