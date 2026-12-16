# Workspace validation qualification

These drivers compare the production memory-minimal and temporary-workspace APIs.
They are excluded from the production library. The historical stack investigation
under `experiments/validation` remains unchanged and supplies its fixture generator,
ABI stack-switch wrappers, timers and environment capture.

Run `run_host.py` with GCC and DTC on PATH. Build physical images with
`build_hardware.py`, Arm GNU 12.3.Rel1 and DTC. `qualify_target.py` runs the installed
package regression and then the bounded RAM-only measurements for an approved
probe. OpenOCD executable and, when necessary, scripts must be supplied explicitly.
Use a fresh `--results-dir` with `run_host.py`, `qualify_target.py` and
`run_hardware.py`; existing evidence is deliberately not overwritten.
`compare_baseline.py --baseline <commit> --results-dir <fresh-directory>`
alternates baseline/current host measurements on one CPU with identical tools.

Every physical case uses a freshly watermarked, aligned 8 KiB static stack,
initialised while executing on the separate control stack. Both strategies receive
independent trials. A standard fixture also receives 1/100/1000 parsing trials.
The timed callback includes parse and result checking but excludes watermarking
and stack switching. Sizing is measured separately. Caller scratch is static and
independent of both stacks and the immutable DTB.

The historical 128 KiB scratch footprint is retained. Representative and
phandle-dense DTBs fit through 512 peripherals; property-dense DTBs fit through 128.
The 256/512 property-dense cases are measured on the host and explicitly marked
not run physically. No larger scratch range or flash storage is assumed safe.
