# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
"""Independent libfdt/fdtget checks of values asserted by the C++ API tests."""
import subprocess,sys
fdtget,fixture=sys.argv[1:]
def query(*args):return subprocess.check_output([fdtget,*args],text=True).strip()
assert query('-t','x',fixture,'/soc/serial@100','reg')=='100 80 200 20'
assert query('-t','s',fixture,'/soc/serial@100','compatible')=='themis,uart ns16550'
assert query('-t','s',fixture,'/aliases','serial0')=='/soc/serial@100'
assert query('-t','x',fixture,'/soc','ranges')=='0 0 40000000 10000'
assert query('-l',fixture,'/soc').splitlines()==['serial@100','serial@300']
print('libfdt/fdtget independent fixture values PASS')
