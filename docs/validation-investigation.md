# Themis validation and stack investigation — owner review

Measured 16 December 2026. Production baseline: `f213a650d279a7410dac5c0f33ada78df94368f5`; presentation-only parent: `73cfd51d4a86cfb6df7e21c791c11febce44d346`. This investigation changes documentation and adds isolated experiments. It does not optimise the production parser, alter its API, or supersede historical release qualification. Raw results and reproducible drivers are under `experiments/validation/`.

## Findings and recommended decision

The reported approximately 36-fold cost increase is reproducible. Host `-O2` representative parsing grows 35.0× from 16 to 128 peripherals and 564.1× from 16 to 512. The main cause is repeated scans of earlier sibling subtrees to detect duplicate names. Phandle-rich descriptions add another quadratic scan. Discovery scales approximately linearly for the measured one-shot compatible lookup. Stack use is constant in the measured cases. Preserve the current parser for this release decision; separately approve a bounded-workspace validation prototype if large-tree startup latency is a requirement. Do not treat the current work budget as a time deadline.

## Label compatibility

The 31-character restriction applies to DTB property names, not to DTS labels that disappear during compilation. DTSpec v0.4 §2.2.4.1 limits property names to 1–31 characters. DTC 1.7.0 accepts a 32-character label, but `dtc -@` exports it as a `__symbols__` property and Themis rejects that property as `malformed`. The 31-character exported case passes. Without `-@`, both labels pass because neither survives in the DTB. All four actual DTC compilations and parser outcomes are recorded in `results/labels.json`. `docs/api.md` now explains this boundary; metadata-node compatibility does not exempt property names or add overlay application.

## Fresh dedicated-stack qualification

An 8,192-byte static stack has an 8-byte-aligned top and 8-byte guards on both sides. Before **each** trial the separate control stack fills the test stack with `0xa5`; the callback then runs through an ARM/Thumb ABI wrapper preserving `r4` and `lr`, with an 8-byte control-stack save. The wrapper restores the original SP. Runtime checks verify the callback SP is in range and 8-byte aligned, both guards remain intact, and all parses succeed. No active-stack region is watermarked. Startup masks IRQ/FIQ on A9 and IRQ on Cortex-M; recorded A9 CPSR after debugger resumes shows IRQ masked and FIQ clear. No FIQ source is configured by the experiment. The runs are polled through a debugger, not interrupt-latency tests.

The 1/100/1,000 trials use the same 1,310-byte standard fixture, with a fresh watermark per repetition count. Values are absolute **written high-water** on the dedicated stack, including callback/parser frames, without subtracting empty-call overhead. They exclude the separate control stack and asynchronous exception frames. Like any watermark, they cannot prove the maximum SP decrement across wholly unwritten padding. The empty callback writes zero bytes. All six representative `dtc -@` sizes also receive an independent one-parse stack trial.
| Target | 1 parse B | 100 parses B | 1,000 parses B | Δ100 B | Δ1,000 B | 16–512 one-parse peaks B |
| --- | --- | --- | --- | --- | --- | --- |
| f207 | 872 | 872 | 872 | 0 | 0 | [872] |
| f407-soft | 872 | 872 | 872 | 0 | 0 | [872] |
| h743-soft | 872 | 872 | 872 | 0 | 0 | [872] |
| pynq-soft | 864 | 864 | 864 | 0 | 0 | [864] |
| zed-soft | 864 | 864 | 864 | 0 | 0 | [864] |

All completed trials report zero parse, alignment and canary errors. Repetition does not increase the observed peak. This is new evidence with a stronger methodology; previous qualification logs remain unmodified.

## Measurement configuration and limits

Hardware: Arm GNU 12.3.Rel1 / GCC 12.3.1, `-Os`, C++20, soft-float ABI, no exceptions/RTTI/LTO, freestanding; Cortex-M uses Thumb, Cortex-A9 uses ARM state. Original parser and independently instrumented namespace are linked as separate translation units. ELF SHA-256 appears in each runner log. Code/data execute from SRAM on Cortex-M, initialized DDR on A9; no clock changes were made.
| Target | Nominal core clock | Recorded cache configuration | Timer |
| --- | --- | --- | --- |
| F207 | 16 MHz HSI | Cortex-M3; no CPU data/instruction cache | DWT CYCCNT |
| F407 | 16 MHz HSI | Cortex-M4; no CPU data/instruction cache | DWT CYCCNT |
| H743 | 64 MHz HSI, DIV1 | CCR I/D cache bits clear; AXI SRAM | DWT CYCCNT |
| PYNQ-Z2 | 650 MHz: 50 MHz ×26 /2 | SCTLR MMU/I/D off; L2 control 0 | 64-bit global timer ×512 |
| ZedBoard | ≈666.667 MHz: 33.333333 MHz ×40 /2 | SCTLR MMU/I/D off; L2 control 1, L1 bypassed | 64-bit global timer ×2 |

Clock values are register-derived nominal frequencies, not oscillator calibrations. Both A9 BOOT_MODE values are `0x5` (PLL bypass strap clear), PLL_STATUS `0x3f`; ARM_CLK_CTRL is `0x1f000200`. PYNQ global-timer prescaler is 255, ZedBoard 0. A9 timers run at CPU/2 before prescaling. Cortex-M counters are extended in software; each uninterrupted timed interval remains below 2³² cycles in these runs. A9 uses stable high/low/high 64-bit timer reads. Debugger polling every five seconds can add stop-time to global-timer measurements; A9 numbers are diagnostic, not jitter-free latency bounds. Cache-disabled A9 results must not be extrapolated to cached deployment performance. H743 reset-clock measurements likewise do not represent its maximum operating frequency.

Host: GCC 11.4.0, x86-64 Intel i7-8700K, nominal 3.70 GHz, powersave governor/DVFS active, no core affinity or cache flushing. Uninstrumented parsing is the median of five steady-clock samples. Discovery and instrumented parsing use separate samples. Host timings compare algorithms, not real-time guarantees. Both `-O2` and `-Os` results are retained.

The representative corpus contains one simple bus, five properties per peripheral (compatible, reg, status, clocks, interrupts), two providers and DTC-generated symbols. The phandle-dense variant adds one phandle per peripheral. The property-dense variant adds 24 properties per peripheral. These are controlled synthetic hardware descriptions, not a survey of production vendor DTBs. Physical runs cover the representative corpus; dense variants are host-only. All generated fixtures use DTC 1.7.0 `-@`; hashes and sizes are retained.

## Parsing, validation and discovery

The public `parse()` performs validation; there is no public non-validating parse mode. Thus baseline “parse” below means the complete existing parse/validation call. Experimental scopes separately measure header/setup, reservations, main structure walk, sibling duplicate scans, property duplicate scans, phandle scans and semantic checks. Scope timings include instrumentation overhead and are not equivalent to an optimised validation-free parser. Discovery is a separate `find_compatible("themis,peripheral", N-1)` call after successful parsing.
| Peripherals | DTB bytes | Host O2 parse µs | Host Os parse µs | O2 discovery µs | O2 instrumented / baseline |
| --- | --- | --- | --- | --- | --- |
| 16 | 2598 | 33.656 | 64.810 | 4.966 | 1.67× |
| 32 | 4646 | 98.111 | 190.263 | 9.495 | 1.51× |
| 64 | 8742 | 322.707 | 696.336 | 13.843 | 1.60× |
| 128 | 16934 | 1177.577 | 2416.850 | 25.325 | 1.47× |
| 256 | 33318 | 4560.710 | 9353.927 | 48.741 | 1.37× |
| 512 | 67110 | 18983.986 | 36048.111 | 97.153 | 1.42× |

### Uninstrumented physical parse cycles

| Peripherals | f207 | f407-soft | h743-soft | pynq-soft | zed-soft |
| --- | --- | --- | --- | --- | --- |
| 16 | 1,681,270 | 1,767,577 | 1,501,789 | 19,961,344 | 18,671,186 |
| 32 | 4,920,002 | 5,148,493 | 4,212,344 | 57,519,104 | 53,821,162 |
| 64 | 16,681,306 | 17,393,077 | 13,987,244 | 195,671,040 | 183,065,942 |
| 128 | 61,339,274 | 63,813,257 | 50,952,212 | 712,621,056 | 667,112,962 |
| 256 | 235,196,079 | 244,377,073 | 194,543,264 | 2,767,379,968 | 2,594,635,276 |
| 512 | 910,923,859 | 946,394,381 | 741,566,181 | 10,610,513,920 | 9,944,219,556 |

Full per-size discovery cycles, instrumented cycles, stage counters, raw environment registers and loaded ELF identities are in each target’s `results.json`. Direct baseline timing excludes stack-switch and watermark work; a separate harness-inclusive timing is retained to avoid conflating the two.

### Repeated scan counts and costs

| Corpus | N | Sibling starts / token reads / time | Property starts / token reads / time | Phandle starts / token reads / time |
| --- | --- | --- | --- | --- |
| representative | 128 | 132 / 58,603 / 90.6% | 655 / 1,954 / 4.2% | 2 / 16 / 0.0% |
| representative | 512 | 516 / 922,411 / 97.5% | 2,575 / 7,714 / 1.1% | 2 / 16 / 0.0% |
| phandle-dense | 128 | 132 / 66,859 / 45.5% | 783 / 2,722 / 2.3% | 130 / 68,240 / 49.5% |
| phandle-dense | 512 | 516 / 1,053,739 / 48.1% | 3,087 / 10,786 / 0.6% | 514 / 1,059,344 / 50.6% |
| property-dense | 128 | 132 / 256,747 / 77.9% | 3,727 / 55,714 / 18.3% | 2 / 16 / 0.0% |
| property-dense | 512 | 516 / 4,074,283 / 93.1% | 14,863 / 222,754 / 5.6% | 2 / 16 / 0.0% |

For the 128-peripheral representative host profile, sibling scans take 1,566.753 µs, property scans 72.614 µs and phandle scans 0.788 µs; at 512 they take 26,331.030 µs, 290.606 µs and 0.759 µs respectively. These are instrumented costs, not baseline attribution.

At 128 representative peripherals, sibling duplicate validation consumes 90.6% of instrumented time; at 512 it is 97.5%. The 128 case starts 132 sibling scans but performs 58,603 token reads; the 512 case performs 922,411. Those scans traverse earlier sibling subtrees, re-reading property names and values to reach the next sibling. Property duplicate checks rescan earlier properties of the current node. Phandle checks rescan the preceding structure globally; 514 phandle scan starts at 512 dense peripherals cause 1,059,344 token reads and account for 50.6% of instrumented time. These counters explain the scaling independently of CPU clock or timer noise.

For total structure size B, node count N and phandle count H, conservative scan work is O(BN + BH), plus per-node property duplicate work proportional to Σ pᵢ². With fixed property count and increasing flat siblings, the dominant terms are quadratic. With fixed N and many properties in a node, property duplicate checks become quadratic in that property count. Name/value revalidation increases each token-read cost. A finite depth limit bounds stack use, not sibling scan count.
| N | Representative O2 µs | Phandle-dense O2 µs | Property-dense O2 µs |
| --- | --- | --- | --- |
| 16 | 33.656 | 67.303 | 335.254 |
| 32 | 98.111 | 212.604 | 842.949 |
| 64 | 322.707 | 778.648 | 2462.978 |
| 128 | 1177.577 | 2825.720 | 7838.246 |
| 256 | 4560.710 | 11413.655 | 28331.363 |
| 512 | 18983.986 | 43652.354 | 105869.035 |

The full experiments use an explicit 1 GiB work allowance to measure completion. Default-budget parsing is recorded separately: representative-512 charges 22,579,687 units and phandle-dense-512 51,383,783; both pass the 64 MiB default. Property-dense-512 needs 122,370,535 and returns `resource_limit` under the default, then passes with the experimental higher allowance. No production defaults were changed. Work units bound charged traversal effort, not nanoseconds; raising the budget admits more quadratic work.

## Architectural alternatives — no production implementation change

### Without additional memory

A first bounds/structure/name-validation pass followed by a trusted internal token walker could avoid repeatedly validating already-checked names during duplicate scans. Reusing already known parent offsets and reducing repeated property decoding could further lower constants. This must preserve validation ordering, exact malformed-input rejection and work-budget charging. It would still be quadratic: there is no retained index of earlier siblings or phandles. Sorting the input in place is incompatible with borrowed immutable DTBs. A Bloom filter alone cannot establish uniqueness; collisions still require exact comparison. These possibilities are architectural recommendations only; no speed-up is claimed without a prototype.

### Bounded caller-provided temporary workspace

The isolated `workspace.cpp` prototype indexes exact duplicate keys into caller-owned records, then uses nonrecursive heapsort and adjacent exact comparisons. It allocates nothing inside indexing/sorting; only the host harness allocates its supplied buffer. Keys distinguish sibling parent/name, node/property name and global phandle value, retaining phandle owners so the two spelling aliases on one node are allowed. Capacity exhaustion fails explicitly. The prototype requires an **already validated immutable DTB** and does not replace structural, semantic or malformed-input validation. Its times below are duplicate-index feasibility measurements, not complete parser times or demonstrated integrated speed-ups.
| N | Records | Workspace bytes | Additional fixed depth bytes | Index + sort + check O2 µs |
| --- | --- | --- | --- | --- |
| 16 | 117 | 2340 | 256 | 7.323 |
| 32 | 213 | 4260 | 256 | 14.548 |
| 64 | 405 | 8100 | 256 | 34.866 |
| 128 | 789 | 15780 | 256 | 64.943 |
| 256 | 1557 | 31140 | 256 | 144.548 |
| 512 | 3093 | 61860 | 256 | 296.989 |

The prototype uses 20-byte records: 61,860 bytes for representative-512; 82,340 for phandle-dense-512; 307,620 for property-dense-512. All 18 fixtures pass, including insufficient-capacity and injected-duplicate checks. ASan/UBSan/LeakSanitizer passes all 18 cases; the first LeakSanitizer attempt could not run under the ptrace sandbox and was repeated outside it. Heapsort offers bounded O(K log K) key comparisons without recursion or hash-collision attacks, plus one linear indexing pass; exact string-comparison cost remains part of the bound.

A production-oriented design could store only node parent/name-offset pairs and phandle value/owner pairs globally, and reuse a small property-offset buffer per node. With 32-bit offsets and 8-byte pairs, representative-512 needs roughly 4.2 KiB for node/phandle records plus depth bookkeeping and a per-node property buffer, rather than retaining all 3,093 prototype records. This is a layout estimate, not a built implementation or measured speed result. An open-addressed table at ≤50% occupancy could approach expected linear validation but roughly doubles slot storage and requires an adversarial collision/probe bound or deterministic fallback. A small fixed workspace with fallback scans would reduce typical cost while retaining a quadratic worst case.

Recommended owner decision: retain the existing API/default allocation-free path for compatibility; authorise a separate design for optional caller workspace only if the measured large-tree latency is unacceptable. Require a sizing contract, deterministic capacity failure, unchanged acceptance/error classifications, explicit work accounting and adversarial tests before discussing any public overload. Prefer a deterministic sorted index when worst-case guarantees matter more than average throughput. A discovery index is a separate need: these one-shot queries scale linearly and do not justify adding one now.

## Evidence, safety and reproduction

All five targets use RAM-only loading with a bounded scratch span, backup/restore and original-firmware restart. Native ZedBoard USB is untouched. No flash, storage, frozen library, production header, build configuration or historical qualification record was changed. The first A9 OpenOCD attempts crashed during debugger setup before RAM loading when GDB was disabled; one retry using the established enabled-GDB configuration completed. The failed logs are retained. Separate clock-register reads initially failed because targets were running; bounded halt/read/resume checks then succeeded. Final logs retain cleanup results and resource-release verification.

Reproduce host experiments with `python3 experiments/validation/run_host.py` in an environment providing GCC and DTC. Build physical images with `python3 experiments/validation/build_hardware.py` using Arm GNU 12.3.Rel1 and DTC on PATH. Hardware execution requires the approved probe mappings and existing board state; use `run_hardware.py` with the recorded OpenOCD executable/scripts. Do not treat these commands as authority to connect or recover other hardware. The generated instrumented copy is guarded by the original parser SHA-256. Reference material: DTSpec v0.4 checked-in excerpt; ARM AAPCS32 2025Q1 stack constraints; ST PM0214/PM0253 and RM0033/RM0090/RM0433; AMD UG585 §8.3/§25 and register appendix; PYNQ-Z2 manual v1.1 and ZedBoard hardware guide v2.2 clock sections. Vendor documents retain their original attribution in the local reference cache.
