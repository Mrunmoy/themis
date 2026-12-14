#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
import subprocess,sys
output=subprocess.check_output([sys.argv[1],'-u',sys.argv[2]],text=True)
for symbol in ['malloc','calloc','realloc','free','_Zn','__cxa_throw','__gxx_personality','__throw','pthread','syscall']:
 if symbol in output:raise SystemExit('Forbidden runtime dependency: '+symbol)
print('No allocation, exception, RTTI/OS runtime dependencies in core symbol imports')
