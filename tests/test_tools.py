# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
import importlib.util,pathlib,subprocess,tempfile,sys,shlex
spec=importlib.util.spec_from_file_location('themis_tool',pathlib.Path(__file__).parents[1]/'tools/themis.py');m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
data=pathlib.Path(sys.argv[1]).read_bytes()
assert m.embed(data)==m.embed(data)
for name in ['class','int','foo__bar','_private','bad-name','9test','']:
 try:m.embed(data,name)
 except ValueError:pass
 else:raise AssertionError(name)
with tempfile.TemporaryDirectory() as tmp:
 p=pathlib.Path(tmp);(p/'blob.hpp').write_text(m.embed(data));(p/'main.cpp').write_text('#include "blob.hpp"\nstatic_assert(sizeof(themis_assets::device_dtb)>40);\nint main(){}\n')
 subprocess.run([sys.argv[2],*shlex.split(sys.argv[3] if len(sys.argv)>3 else ''),'-std=c++20','-fsyntax-only',str(p/'main.cpp')],check=True)
print('deterministic embedding and identifier regressions PASS')
