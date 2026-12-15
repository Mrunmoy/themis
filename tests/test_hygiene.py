#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
"""Exercise standalone archive and Git inventory modes with clean/dirty inputs."""
import pathlib, shutil, subprocess, tempfile
checker = pathlib.Path(__file__).with_name('check_hygiene.py')
with tempfile.TemporaryDirectory() as tmp:
 root = pathlib.Path(tmp)
 (root/'tests').mkdir()
 shutil.copyfile(checker, root/'tests/check_hygiene.py')
 (root/'README.md').write_text('Copyright (c) 2026 Mrunmoy\n')
 def run(expected):
  p = subprocess.run(['python3', str(root/'tests/check_hygiene.py')], capture_output=True, text=True)
  assert (p.returncode == 0) == expected, p.stdout + p.stderr
 run(True)
 (root/'README.md').write_text('/' + 'home/example/private/source\n')
 run(False)
 (root/'README.md').write_text('Safe source\n')
 subprocess.run(['git','init','-q',str(root)],check=True)
 subprocess.run(['git','-C',str(root),'add','.'],check=True)
 run(True)
 (root/'README.md').write_text('/' + 'home/example/private/source\n')
 run(False)
print('Git/archive hygiene regressions PASS')
