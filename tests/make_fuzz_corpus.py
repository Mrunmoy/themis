#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
"""Identical local/CI seed coverage from standard DTC-produced descriptions."""
import pathlib, shutil, subprocess, sys
root=pathlib.Path(__file__).resolve().parents[1]
out=pathlib.Path(sys.argv[1]);out.mkdir(parents=True,exist_ok=True)
shutil.copyfile(root/'tests/historical/board.dtb',out/'historical.dtb')
for source in [root/'tests/fixture.dts',root/'tests/review.dts',root/'tests/extents.dts',root/'tests/metadata.dts',*sorted((root/'examples/boards').glob('*.dts'))]:
 flags=['-f','-Wno-interrupts_property'] if source.name=='review.dts' else ['-@'] if source.name=='metadata.dts' else []
 subprocess.run(['dtc',*flags,'-I','dts','-O','dtb','-o',str(out/(source.stem+'.dtb')),str(source)],check=True)
print('Generated historical, fixture, review, extent and board seeds')

# Exercise both validation strategies with the investigation's three scaling families.
scaling=out/'scaling-build'
subprocess.run(['python3',root/'experiments/validation/generate.py',scaling],check=True)
for blob in scaling.glob('*.dtb'):shutil.copyfile(blob,out/blob.name)
shutil.rmtree(scaling)
