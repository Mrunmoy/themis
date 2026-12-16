# Workspace candidate — final correction qualification

16 December 2026. Approved baseline: `5e687ea84bb893407373af76cd0123895d53365b`.
Final production implementation: `953ccb95a8edebb1bd735760dc9ee87b07543565`.
The exact final source/evidence commit, CI and artifact hashes are recorded in
`dist/provenance.json` and `dist/verification.json`. No merge, tag or publication.

## Correction closure

1. `docs/release.md` and `evidence/README.md` now identify current workspace evidence.
   `docs/r1-qualification.md` carries an explicit superseded notice; its historical
   findings and measurements remain intact. The approved workspace report and all
   prior raw evidence remain unchanged.
2. `duplicate_table::append()` computes record capacity before multiplication or
   either write, returning `insufficient_workspace` without modifying storage or
   count when full. The constructor fixes stride to one or two words, so capacity
   uses a constant divide-by-two/shift for two-word records, avoiding software
   division on Cortex-A9. Since count is less than floor(words/stride), both record
   offsets and count increment are representable. All three append callers
   propagate the explicit error. No public API, sizing formula or DTB lifetime
   contract changed; input must remain immutable, including throughout parsing.
   White-box regressions cover zero/exact/odd capacity, both record widths,
   canaries, repeated exhaustion, clear/reuse and each caller's error propagation.
   Artificially shortened internal partitions exercise failures without mutating
   the input. Removing the guard makes the regression fail.
3. New distributable ledger identifiers are repository-relative, anchored by
   exact Git identities and hashes. Local checkout locations are not ledger
   identifiers. Original logs, compiler provenance and executed ELFs remain in
   a separately hashed raw archive; only checkout prefixes are normalised in
   distributable logs/metadata. Legitimate attribution and historical evidence
   are preserved.

## Current verification

All **17 native and 17 ASan/UBSan/LeakSanitizer test groups** pass, including
existing differential malformed/duplicate/resource-limit tests and the new
capacity boundary regression. Differential fuzzing passed **12,532 executions
in 302 seconds**. All eight independent ARM installed-package consumers
build/link with Arm GNU 12.3.Rel1, `-Os`, no exceptions/RTTI. Fresh native installed
consumer and extracted-package verification are recorded in the final ledger.

The sandbox's ptrace restriction prevented LeakSanitizer shutdown in an initial
run. Unrestricted sanitizer and fuzz runs pass; failed environment attempts and
the empty sandbox-generated artifact remain preserved as intermediate evidence.
The first guard used a runtime divisor; ARM disassembly exposed its avoidable
software division. Its 96 physical cases and initial timing investigations are
explicitly intermediate, not final-revision qualification. The final guard was
rebuilt and qualification restarted. No parser optimisation beyond this local
capacity check was introduced.

## Final physical qualification

| Target | Package checks / failures | Performance cases / failures | Representative-512 fast cycles | Change from approved | Stack bytes, minimal / fast, at 1/100/1000 parses |
| --- | --- | --- | --- | --- | --- |
| f207 | 306 / 0 | 16 / 0 | 32,514,357 | +1.29% | [1004, 1004, 1004] / [1524, 1524, 1524] |
| f407-soft | 306 / 0 | 16 / 0 | 34,725,937 | -0.32% | [1004, 1004, 1004] / [1524, 1524, 1524] |
| h743-soft | 306 / 0 | 16 / 0 | 36,497,950 | -6.15% | [1004, 1004, 1004] / [1524, 1524, 1524] |
| pynq-soft | 306 / 0 | 16 / 0 | 501,976,576 | +8.36% | [988, 988, 988] / [1508, 1508, 1508] |
| zed-soft | 306 / 0 | 16 / 0 | 440,251,246 | +0.23% | [988, 988, 988] / [1508, 1508, 1508] |

**All five final targets are qualified.** H743 was pending in candidate
`81ed3820a9b994242afca7987e9dede6844bb897` while its probe was disconnected. After
the owner reconnected probe 1029, the unchanged final implementation passed its
package regressions and all 16 measurements. The earlier failed connection logs
and intermediate runs remain preserved. Current H743 results are under
`experiments/workspace/corrections-results/h743-return/`. All 45 qualification
inputs are byte-identical to the previous candidate; this completion changes
only documentation and evidence. No implementation changes or USB reconnection
were performed by the qualification runner.

All completed final trials have zero malformed/resource-limit, parser, alignment
or canary failures. A fresh, aligned, static 8 KiB stack is watermarked from the
separate control stack before every trial. Peak written consumption is unchanged
and has zero repetition growth. This excludes unwritten padding and asynchronous
exception frames. Required representative-512 scratch remains **4,164 bytes**;
phandle-dense-512 needs 8,264 and property-dense-512 4,260 bytes.

The physical matrix uses representative/phandle-dense 16–512 and property-dense
16–128. Dense 256/512 remain host-only because their DTBs exceed the approved
128 KiB total RAM footprint. Tests include actual DTC `-@` descriptions, one-word
workspace shortage, work/node exhaustion, bad magic and truncation. Loaded ELF
hashes are retained. Completed targets restore their original firmware and release
debug resources. ZedBoard native USB remains untouched.

## Performance comparison

The isolated comparison alternates approved/current binaries for six pairs per
case, each invocation taking the median of five parses, pinned to one host CPU.
Both use GCC 11.4 and identical compiler options/DTBs. DVFS remains active and
caches are not flushed; all samples are preserved, including earlier noisy runs.

| Host optimisation | Median accelerated change across 18 cases | Per-case change range |
| --- | --- | --- |
| -O2 | -0.37% | -4.05% to +1.54% |
| -Os | -1.70% | -5.12% to +5.48% |

No material performance regression is observed across the measured host and
all-five-board matrices. The aggregate physical comparisons below preserve
individual diagnostic variation rather than treating every sample as identical.

| Target | Median accelerated change | Total accelerated cycles change | Largest per-case increase |
| --- | --- | --- | --- |
| f207 | +1.09% | +1.60% | +2.14% |
| f407-soft | -0.10% | -0.45% | +0.27% |
| h743-soft | -6.93% | -4.72% | -2.15% |
| pynq-soft | +0.78% | +1.71% | +8.36% |
| zed-soft | +0.21% | +0.18% | +0.74% |

Current and baseline cycle/time values for every completed physical case are in
[evidence/workspace-corrections/performance-comparison.json](../evidence/workspace-corrections/performance-comparison.json).
Full host samples and physical registers are in
[experiments/workspace/corrections-results](../experiments/workspace/corrections-results).
Cortex-M uses DWT cycles; A9 uses CPU-equivalent global-timer cycles and may include
debugger halt time. Nominal clocks remain F207/F407 16 MHz, H743 64 MHz, PYNQ 650 MHz,
ZedBoard approximately 666.667 MHz. Cache/MMU configuration follows the approved
uncached diagnostic methodology, not a deployment-cache performance guarantee.
No measured Cortex-M interval wraps its 32-bit counter. No workspace or stack
regression is observed; scaling and unchanged discovery behaviour are retained.

The final verification ledger records exact-commit CI, reproducible packaging,
archive contents, clean extracted-package tests and portable artifact identifiers.
Historical evidence and artwork preservation checks are in
[preservation.json](../evidence/workspace-corrections/preservation.json).
