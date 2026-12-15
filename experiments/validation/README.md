# Validation and dedicated-stack investigation

Experimental work for owner review. Production src/device_tree.cpp and all public
headers remain byte-identical to the qualified candidate. Generated instrumented
source, standalone drivers and temporary workspace prototypes are separate from
the production build and API. Existing qualification evidence is not overwritten.

The dedicated test stack is statically allocated, 8-byte aligned and filled only
while executing on the separate control stack. An ABI-preserving ARM/Thumb wrapper
switches stacks for one callback; interrupts stay masked. Each 1/100/1000 trial
gets a fresh watermark and guard checks. Record absolute written high-water,
empty-callback overhead and differences, not cumulative earlier-test watermarks.

Validation profiling separates structural/header work, sibling duplicate scans,
property duplicate scans, phandle scans and semantic property checks. Baseline
and instrumented timings are distinct; instrumentation overhead is measured.
No production optimisation or new public API is proposed for merging by this work.

See [the owner-review report](../../docs/validation-investigation.md) for results,
clock/cache configuration, timer limitations and architectural recommendations.

Reproduce host results with `python3 experiments/validation/run_host.py` (GCC and
DTC on PATH). Cross-build with `python3 experiments/validation/build_hardware.py`
(Arm GNU 12.3.Rel1 and DTC on PATH). The hardware runner requires explicit
`--openocd` and optionally `--scripts`; use `--results-dir` pointing to a fresh
output directory to preserve recorded raw evidence. It refuses to overwrite
existing binary reports. Never run it against an unapproved target or probe.

OpenOCD raw logs retain original whitespace and failed connection attempts.
Recorded timings include diagnostic instrumentation and debugger limitations
specified in the report. The workspace prototype consumes already validated
input; it is not a production parser or a substitute for malformed-input checks.
