> Historical results for candidate `4aa407440f37402406129a320825c2bbcbfeaa08`.
> Superseded by [second review closure](review-closure.md); evidence is archived in
> `evidence/baseline-4aa4074/`. None of these physical results qualify changed code.

# Independent review resolution — Themis v0.1.0

Reviewed baseline: `ed18dade2a5ac9e6cad251d34788e6b8dc8b048e`.
Review date: 15 December 2026 (Australia/Sydney). Private release candidate;
no tag or public release. The final commit and artifact digest are recorded by
`dist/provenance.json`, and final CI/archive verification by `dist/verification.json`.

## 1. Interrupt-parent resolution

DTSpec v0.4 §2.4 and §2.4.1 say an interrupt-parent edge is the explicitly named
phandle or, when absent, the structural parent. The logical hierarchy is a DAG;
§2.4.2 defines the controller marker as an empty property. §2.4.1 gives
interrupts-extended precedence. The pinned specification in reference/ was read
against the implementation; no Linux-specific cell layout was substituted.

**Demonstrated and corrected:** an explicit edge to an intermediate node without
#interrupt-cells previously stopped too early and returned unsupported. Resolution
now follows successive explicit/structural edges until the immediate interrupt
domain. Constant-space Brent detection rejects cycles, including self references.
A cascaded controller's child stops at that controller; the controller's own
interrupt output follows its upstream parent. Ordinary and extended paths now
both reject nonempty interrupt-controller markers as malformed.

Regression coverage includes inherited parents through intermediate structural
nodes, explicit overrides, indirect explicit edges, immediate structural parents,
cascaded controllers, extended precedence and differing argument widths, index
exhaustion, dangling/zero/reserved/wrong-size references, truncated arguments,
missing controller cells, malformed controller markers, cycles, and unsupported
ordinary/extended interrupt-map routing. `tests/review.dts` intentionally includes
malformed semantic cases; only its DTC interrupt lint is disabled, avoiding a
DTC 1.7.0 assertion on a malformed phandle property. Production board compilation
still uses ordinary DTC validation. The new regression failed before the fix.

## 2. Query complexity and validation work

`tests/measure_queries.py` creates reproducible synthetic SoC-shaped descriptions
with 64/256/1024 devices (registers, compatibility, clocks, interrupts, ranges),
and adversarial provider lists/cyclic interrupt graphs of the same sizes. They
are scaling fixtures, not claims about complete physical-board descriptions.
The SoC blobs are 8,718 / 33,294 / 134,670 bytes; adversarial blobs are
4,812 / 18,636 / 74,028 bytes. Raw measurements are in evidence/review/.

**Demonstrated and corrected:** name termination was scanned before charging its
work. An 8 MiB unterminated name with a 20-unit budget consumed about 2.99 ms and
reported malformed. Charging before each byte read now returns resource_limit in
about 0.74 microseconds; 1 KiB and 1 MiB cases likewise reject promptly. Token
headers, property payload and padding charges also precede use. Regression tests
check exhaustion before termination scanning and the exact pass/fail boundary for
a valid fixture's minimum budget. This is a charged-work limit, not a hardware
instruction counter or wall-time deadline; fixed header work remains constant.

On this host, representative final single-run costs were:

| Fixture | Parse | Clock reference list | Interrupt resolution |
|---|---:|---:|---:|
| 64-device SoC | 0.28 ms | <0.001 ms | 0.005 ms |
| 256-device SoC | 3.46 ms | <0.001 ms | 0.015 ms |
| 256-provider adversarial | 5.65 ms | 2.86 ms | 5.64 ms, malformed cycle |
| 1024-provider adversarial, raised budget | 88.69 ms | 43.20 ms | 89.23 ms, malformed cycle |

Both 1024-size fixtures exceed the default 64 MiB work allowance; a deliberately
raised 1 GiB allowance was used for their complete-query measurements. Timings are
observations, not WCET or cross-machine acceptance thresholds. The benchmark also
measures missing compatible/phandle discovery and absolute paths.

The corrected conservative costs are O(B) for full compatible/phandle discovery,
O(D*B) for paths and bus translation, O(A*B) for an A-entry provider array, and
O(N*B) for interrupt graph resolution including cycle detection. Validation can
rescan O(B*(N+P)+R²) work but stops at its configured budget. No recursive traversal,
allocated index, hidden query cache or new public view state was introduced.

**Bounded-query decision:** no additional query API is necessary for this release's
boot/discovery use. Existing byte/node/depth admission limits bound query inputs;
callers can use e.g. 16 KiB / 64 nodes / depth16 and retain the resulting node and
property views after discovery. Default limits are not a hard realtime contract.
Large/untrusted descriptions should be rejected or queried outside deadline/ISR
paths. If future callers require per-call cancellation while admitting large DTBs,
a shared optional query-work context would be justified; it is deliberately not
added without that requirement. The measured long-chain costs remain a limitation.

## 3. Property-string policy

DTSpec v0.4 §2.2.4 specifies printable NUL-terminated strings, but does not mandate
an ASCII-only encoding. The existing decoder's printable ASCII subset (0x20–0x7e)
is retained and now explicitly distinguished from a universal specification rule.
No locale or Unicode feature is added. Empty strings and generic list entries
are supported; controls, DEL, non-ASCII sequences and missing terminators fail
string decoding. Compatible requires nonempty entries. Known standard string
properties are validated under this subset at parse time; unknown/binary payloads
remain accessible unchanged through bytes(). Tests cover both ASCII endpoints,
empty list entries, controls, DEL, a UTF-8 sequence, malformed termination and
parse-time rejection when the same non-ASCII payload is named model.

## 4. Repository and artifact hygiene

The baseline commit's author/committer attribution and MIT notices are preserved.
DTSpec Apache-2.0 notices and factual hardware identities remain intact. Existing
qualification evidence is moved byte-for-byte into evidence/baseline-ed18dad/;
it is explicitly historical, not evidence for changed code. Current physical
reports are separate. Source, documentation, metadata, generated logs and archives
are checked for unintended local paths, credentials, employer references and
unrequested promotional attribution. New logs normalize only path prefixes and
trailing whitespace. Vendor PDFs, build caches, unrelated RAM backups and core
dumps are excluded from the source package. No other ecosystem repository changes.

The archive contains only Git-tracked files under a fixed package prefix. Its
provenance identifies the commit; deterministic repeat packaging and a clean
archive extraction/install/consumer build are required. No tags or releases are
created. An unchanged baseline archive remains available separately.

## 5. Final qualification and limits

Nine host regression groups, ASan/UBSan, TSan, bounded fuzzing, native installation,
eight ARM soft/hard-float installed-package consumers and remote CI are rerun for
the final revision. Environment workarounds remain the previously documented
non-PIE ASan configuration with LSan disabled under ptrace, and ASLR-disabled TSan.
The fuzz corpus includes the new interrupt graph and adversarial provider fixtures.

The physical firmware now includes the review fixture and executes **242 checks**.
Final connected-board results and release verification are appended below. Views
remain 28/32/16 bytes on ARM, with no allocation or OS dependency. Numeric address
widths above 64 bits, bus-specific PCI encodings, interrupt-map nexus routing and
runtime overlays remain unsupported. Hard-float profiles are linked, not separate
physical floating-point workloads. Independent review and explicit approval remain
required before release.

### Historical physical results (4aa4074)

| Target | Checks | Parse cycles | Mean path+translation cycles | Stack high-water |
|---|---:|---:|---:|---:|
| F207, J-Link 69656876 | 242 / 0 failures | 463888 | 200645 | 1552 B |
| F407, CMSIS-DAP 0552 | 242 / 0 failures | 526756 | 238278 | 1552 B |
| H743, CMSIS-DAP 1029 | 242 / 0 failures | 589697 | 254102 | 1552 B |
| PYNQ-Z2, FT2232 1234-tul | 242 / 0 failures | 6673429 | 2874279 | 1544 B |
| ZedBoard, FT232H 210248452198 | Not connected; final-revision run pending | — | — | — |

The F207/F407/H743 identities were re-read before RAM writes, and PYNQ's serial,
TAP and original boot vector were revalidated. All four runs restored scratch RAM
and reported CLEANUP_OK. Existing F407/H743 USB firmware reappeared afterward;
no debug or serial holders remained. The ZedBoard adapter was absent on discovery
and recheck. Its baseline pass is not reused for this changed implementation;
its eight-profile cross-build remains valid build evidence only. Native USB was
not enabled or reconnected. Timing includes the same query/assertion overhead as
the baseline and is not a clock-normalized throughput comparison. The stronger
bytewise work charging has a measurable constant-factor cost.

The final local bounded fuzz campaign completed **114725 executions in 46 seconds**,
with no crash or sanitizer finding. Public API signatures and ARM view sizes are
unchanged. Updated ELF/DTB hashes and source inputs are recorded separately from
the archived baseline evidence.
