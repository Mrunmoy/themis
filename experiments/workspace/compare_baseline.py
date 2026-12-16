#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
"""Alternate baseline/current host measurements with identical tools and CPU affinity."""
import argparse, hashlib, json, os, pathlib, statistics, subprocess, tempfile
root = pathlib.Path(__file__).resolve().parents[2]
p = argparse.ArgumentParser()
p.add_argument('--baseline', required=True)
p.add_argument('--results-dir', type=pathlib.Path, required=True)
a = p.parse_args()
a.results_dir.mkdir(parents=True, exist_ok=True)
output = a.results_dir / 'paired-host.json'
if output.exists():
    raise SystemExit('Refusing to overwrite paired measurements')
baseline = subprocess.check_output(['git', '-C', root, 'rev-parse', a.baseline], text=True).strip()
header = subprocess.check_output(['git', '-C', root, 'show', baseline + ':include/themis/device_tree.hpp'])
assert header == (root / 'include/themis/device_tree.hpp').read_bytes()
source = subprocess.check_output(['git', '-C', root, 'show', baseline + ':src/device_tree.cpp'])
cpu = max(os.sched_getaffinity(0))
os.sched_setaffinity(0, {cpu})
rows = []
with tempfile.TemporaryDirectory() as temporary:
    tmp = pathlib.Path(temporary)
    (tmp / 'baseline.cpp').write_bytes(source)
    for opt in ['O2', 'Os']:
        binaries = {}
        for version, path in [('baseline', tmp / 'baseline.cpp'), ('current', root / 'src/device_tree.cpp')]:
            binary = tmp / version
            subprocess.run(['g++', '-std=c++20', '-' + opt, '-fno-exceptions', '-fno-rtti',
                            '-I' + str(root / 'include'), path,
                            root / 'experiments/workspace/benchmark.cpp', '-o', binary], check=True)
            binaries[version] = binary
        for fixture in json.loads((root / 'build/workspace/fixtures/manifest.json').read_text()):
            samples = {'baseline': [], 'current': []}
            for trial in range(6):
                order = ['baseline', 'current'] if trial % 2 == 0 else ['current', 'baseline']
                for version in order:
                    result = subprocess.run([binaries[version], root / 'build/workspace/fixtures' /
                                             (fixture['case'] + '.dtb')], check=True,
                                            capture_output=True, text=True, timeout=30)
                    samples[version].append(json.loads(result.stdout))
            row = dict(case=fixture['case'], optimisation=opt, samples=samples)
            for strategy in ['minimal', 'accelerated']:
                medians = {v: statistics.median(s[strategy + '_ns'] for s in samples[v]) for v in samples}
                row[strategy + '_median_ns'] = medians
                row[strategy + '_current_over_baseline'] = medians['current'] / medians['baseline']
            rows.append(row)
output.write_text(json.dumps(dict(baseline_commit=baseline, cpu_affinity=cpu,
    compiler=subprocess.check_output(['g++', '--version'], text=True).splitlines()[0],
    current_source_sha256=hashlib.sha256((root / 'src/device_tree.cpp').read_bytes()).hexdigest(),
    method='6 alternating pairs; each invocation median of 5; DVFS active, caches not flushed',
    rows=rows), indent=2) + '\n')
