> Baseline evidence for ed18dade2a5ac9e6cad251d34788e6b8dc8b048e only.
> Superseded by [independent-review qualification](review-resolution.md).
> Original raw evidence is preserved in evidence/baseline-ed18dad/.

# Themis v0.1.0 release-candidate qualification

Date: 14 December 2026, Australia/Sydney. Status: private RC, pending independent
review and explicit public-release approval. No public release or tag was created.

## Host qualification

Seven CTest groups pass with GCC 11.4 and Clang 14 ASan/UBSan:
API/semantic/concurrency regressions; deterministic malformed mutations; the exact
historical DTB; embedding/identifier tests; historical behavior; independent
handcrafted structural cases; and libfdt/fdtget oracle values. Tests include every
truncated prefix of the 1310-byte fixture, invalid blocks/tokens/string offsets,
phandle conflicts, property ordering, depth limits, parent cell semantics,
malformed/missing/empty ranges, provider argument bounds and borrowed-name lifetime.

Four simultaneous readers each perform 1000 immutable path/translation queries.
The final GCC TSan concurrency test passes with ASLR disabled. On this host,
PIE sanitizer startup could spin or fail because of address mappings, and LSan
cannot operate under the development sandbox's ptrace. Final ASan/UBSan runs use
non-PIE executables and `ASAN_OPTIONS=detect_leaks=0`. Core allocation absence is
separately checked by symbol inspection and fully freestanding linking.
The tests reject sanitizer diagnostics even when a malformed-input process exits 1.

Bounded libFuzzer campaigns use 64 KiB inputs, 128 nodes, depth 32, 200000 parse-work
units and at most 32 nodes / 16 properties per accepted query traversal. The initial
campaign completed 351381 executions in 46 seconds; the final lifetime-fix campaign
completed 239012 executions in 31 seconds with no sanitizer finding or crash.
Fuzzing is finite evidence, not proof of correctness. Logs are in `evidence/`.

## Installed packages and cross compilation

The native installation builds a separate `find_package(themis)` consumer.
Eight ARM GCC 12.3.1 profiles independently install and resolve `themis::themis`:
Cortex-M3 soft; Cortex-M4 soft/hard(fpv4-sp-d16); Cortex-M7 soft/hard(fpv5-d16);
Cortex-A9 soft/hard(NEON); and a separate ZedBoard soft profile. All link complete
bare-metal executables with no unresolved symbols, no libc++/libstdc++ runtime,
no allocation, exception, RTTI or OS imports. The test supplies byte primitives
and links the compiler's integer arithmetic helpers only.

`evidence/cross-profiles.json` records exact image/DTB hashes and sizes;
`qualification-inputs.json` records source inputs. Standard source packages rebuild
per ABI. Five board DTS artifacts were compiled twice to independent output paths
with identical hashes. Release source archives use deterministic Git archive and
gzip metadata, plus SHA-256 and commit provenance. Archive extraction/build and
private remote CI are checked at release preparation; see the final commit's run
results and `docs/release.md` for reproduction.

## Baseline (ed18dad) physical qualification

All five priority platforms passed 220 checks with zero failures. This is actual
standalone RAM execution with embedded DTBs, not an OS or emulator result.
Debug identity reads preceded RAM writes. No flash erase/program, SD, persistent
storage, Ethernet or native ZedBoard USB operation was performed.

| Board | Probe serial | Identity | Parse cycles | Mean lookup+translation cycles | Measured stack high-water |
|---|---|---|---:|---:|---:|
| STM32F207 / Cortex-M3 | 69656876 (J-Link) | DBGMCU20016411; CPUID412fc230 | 382168 | 190657 | 1392 B |
| STM32F407 / Cortex-M4 | 0552 (CMSIS-DAP) | DBGMCU10076413; CPUID410fc241 | 443213 | 230098 | 1392 B |
| STM32H743 / Cortex-M7 | 1029 (CMSIS-DAP) | DBGMCU20036450; CPUID411fc271 | 353522 | 140352 | 1392 B |
| PYNQ-Z2 / Cortex-A9 | 1234-tul (FT2232) | TAP23727093 | 5079207 | 2478706 | 1384 B |
| ZedBoard / Cortex-A9 | 210248452198 (FT232H) | TAP03727093 | 4843440 | 2405873 | 1384 B |

Counts use the core DWT/PMU counter. Parse measures one full 1310-byte fixture
validation. Query timing averages 100 path+translation iterations and includes the
assertion/call overhead. Numbers are a single recorded run, not distributions or
WCET bounds. No wall-time conversion is claimed without independently measuring
clock frequency. M targets run from SRAM/AXI SRAM; A9 runs from initialized DDR
with MMU/L1 caches disabled. These conditions explain why clock/core comparisons
are not application-throughput comparisons. The board DTBs are 510–518 bytes.

For all five ARM ABIs measured, `device_tree`, `node_view`, `property_view` occupy
28, 32, 16 bytes respectively. The core has zero static data/BSS and zero heap.
The complete Cortex-M soft-float library object occupies 9516 bytes of text;
Cortex-A9 soft-float occupies 14800 bytes. Linked test images including both DTBs,
startup, assertions and byte primitives occupy 12391 bytes (M) and 18479–18487 (A9)
of text, zero data, and 16432 bytes of BSS including a deliberately reserved 16 KiB
stack. Stack high-water is measured by a 0xa5 fill; it applies to this fixture and
workload, not every possible client call graph.

## Debugger issues and cleanup

F407 CMSIS-DAP bulk writes were intermittent with both standard and ST OpenOCD.
The final runner uses a slow transfer clock and bounded retries. Successful runs
restored the exact touched RAM range and restarted existing flash firmware.

H743's existing application can prevent normal post-boot examination. Connecting
under hardware reset recovered the expected M7/DBGMCU identity. Qualification
passed; reset-run polling subsequently emitted transient lockup/FPB errors.
Cleanup separately verified the original flash reset vector and resumed its reset
handler with reset vector-catch cleared. The final runner uses that verified
reset-halt/resume sequence and completed without the polling errors. This debug-access limitation is retained
as an operational risk, not hidden as a parser failure.

For A9, OpenOCD 0.12 crashes on SMP resume when its GDB service is disabled. Initial
attempts also encountered automatic cache handling/context problems and a cleanup
timeout. A debugger cache-test marker altered the first PYNQ DDR vector word; it
was restored to the exact value recorded before testing. Final runners disable
SMP grouping and automatic cache handling, gate the original boot-vector format,
back up/restore only the scratch range, and restart the original boot routine.
Final runs report CLEANUP_OK; follow-up checks showed both original images running
with their original MMU/cache setup outside the test scratch region. Live runtime
state is restarted, not preserved. All debug processes exit after qualification.

Hardware runners are lab tools for these explicit probe mappings. Re-discover
identities/ownership before reuse. A disconnected probe, process timeout or power
loss can interrupt restoration; inspect raw logs and recover/reset the existing
image before claiming cleanup. No hardware endurance process is left running.

## Limits and remaining review risks

- Numeric addresses/sizes are limited to 64 bits; PCI/flagged/wider encodings and
  interrupt-map nexus routing return unsupported. No runtime overlays/mutation.
- Validation rescans trade low memory for CPU cost; queries have finite traversal
  bounds but no separate work budget. Benchmark larger real DTBs before deployment.
- Board fixtures describe a minimal memory/serial subset, not complete bindings.
- Physical runs use soft-float builds; hard-float compatibility is cross-linked,
  not a separate physical floating-point workload. F746/Raspberry Pi were not used
  because the priority set already covers M3/M4/M7/A9.
- No optional Hephaestus operation was added; Themis remains independently usable.
- Linux GCC/Clang host tooling and ARM GCC are qualified; Windows/MSVC is not.
- This is implementation self-review. Independent review remains required,
  particularly of malformed-input bounds, interrupt-parent semantics, limits,
  and the hardware-runner recovery behavior.
