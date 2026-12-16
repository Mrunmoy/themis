# Themis v0.1.0 — R1 closure and consolidated qualification

**Superseded historical report.** Current qualification is described in
[workspace corrections](workspace-corrections.md) and
[workspace qualification](workspace-qualification.md). The results below remain
evidence for the R1 candidate only.

Baseline: `9ecfe92ea26e51193fea442600b6403badd49036`. The owner reported independent
acceptance of F1–F6 and distribution, with R1 remaining. This candidate is prepared
for targeted R1 verification and final artifact verification; no tag or publication.
The exact final commit is recorded in dist/provenance.json, with CI and clean
archive verification in dist/verification.json.

## R1 correction and compatibility policy

The implementation change is restricted to node-name validation: exactly
__symbols__, __fixups__ and __local_fixups__ are accepted as direct root children.
Ordinary device names must still start with a letter. Structural regressions reject
unknown underscore prefixes, case variants, unit-address suffixes and nested uses
of the exceptional names. Duplicate-name, bounds and property checks are unchanged.
The metadata is accessible through borrowed node/property views; no fixup resolution,
DTB mutation or runtime overlay application has been added. See api.md for policy
and the DTC object-format documentation reference.

`tests/metadata.dts` is a base tree, with no /plugin/ directive or manually authored
__symbols__ node. Host, fuzz-corpus and ARM builds compile it with actual `dtc -@`.
Tests read its generated symbol, follow the path and resolve the generated phandle.
The shared regression executes on every physical board. A failing pre-fix run is
retained in evidence/review/tdd-r1-red.txt.

## Explicit 32-bit root address regression

The same fixture declares root #address-cells=1. A child bus mapping
<0 0xfffff000 0x2000> with device <0x1000 0x1000> must return overflow.
A mapping ending exactly at 0xffffffff succeeds and returns 0xfffff000/0x1000.
Direct-root register extent overflow and narrowing an identity mapping from two
address cells to the 32-bit root are also checked. These cases run on host and
all physical targets, in addition to the earlier extent suite.

## Host, tooling and distribution checks

Fourteen native CTest groups and all fourteen ASan/UBSan groups pass. TSan passes
concurrent readers, interrupt/string regressions, extents, generated metadata and
the scaling harness. Local sanitizer accommodations remain non-PIE ASan with LSan
disabled and ASLR-disabled TSan; remote CI uses its standard configuration.
The fuzz corpus includes the actual symbol-enabled DTB. The bounded local campaign
completed 63486 executions in 61 seconds without a finding. Public headers and
28/32/16-byte ARM views are unchanged; core symbol inspection still excludes
allocation, exceptions, RTTI and OS runtime imports.

Eight independent ARM installed-package profiles are built. Final exact-commit CI,
repeat archive generation, clean extraction, native installed consumer and all
extracted-package ARM consumer checks are recorded in the generated verification
ledger. Hygiene is checked both with Git inventory and without Git metadata.
No frozen library or other ecosystem repository is changed.

## Physical methodology and bounds

All five approved probes are rediscovered by serial, with device-ID or target and
original boot-vector guards before RAM writes. Qualification uses existing approved
RAM regions, backup/restoration and original firmware restart; no flash/storage
programming, clock changes or native USB reconnection. The expanded images remain
within the existing 128 KiB scratch limit. Firmware completion is polled at five
second intervals, with a 60-second firmware deadline; debugger invocation is
bounded at 150 seconds including transfers and restoration. Existing transfer
retries are bounded. No destructive recovery or endurance process is used.

Each firmware runs the existing valid/malformed/truncation tests, R1/32-bit-root
checks, and three synthetic SoC-shaped descriptions with 16, 64 and 128 peripherals.
These standard DTC -@ descriptions include register windows, compatible/status,
clock references, interrupts, bus ranges and generated symbols. Their sizes are
2598, 8742 and 16934 bytes. They are representative scaling fixtures, not complete
production board descriptions or binding certification.

For each size, the report records parse cycles and discovery cycles (last path,
last compatible match, translation, clock and interrupt lookup). Work-budget=20,
node-limit=8 and byte-limit=blob-size-1 must all return resource_limit. Work-limit
rejection cycles are recorded. Each input is then parsed eight times with a last
path lookup, checking identical borrowed memory and results. Stack high-water
before/after repetition must agree; no heap exists in these standalone consumers.
This demonstrates bounded repeated parsing without observed resource growth, not
an unlimited-duration soak guarantee.

Per-operation cycle deltas use unsigned 32-bit counter subtraction. Repetition
samples accumulate in 64 bits and report a mean, avoiding aggregate counter wrap.
The initial timing precheck exposed aggregate wrap on A9; its original logs remain
in evidence/review/timing-precheck/ and are not final qualification. Final physical
results use the corrected measurement firmware. Stack high-water is cumulative
from startup and includes the harness. Polling/debugger and assertion overhead,
cache state and differing clocks prevent treating these numbers as WCET or direct
cross-board throughput comparisons. Query input limits remain the bound; no
per-query cancellation API was introduced.

## Evidence and release status

All 95 evidence files from the previous candidate are preserved byte-for-byte in
the existing historical directories and baseline-9ecfe92/. Top-level hardware/
contains only current results. Every current report/log records the loaded ELF
SHA-256, checked against cross-profiles.json. Qualification source hashes and
metadata/scaling DTB hashes are recorded. Legitimate attribution, licensing and
historical qualification facts remain intact. No release is published or tagged.

Current physical results and cleanup verification follow below.

## Final physical results

| Profile | Checks / failures | Stack high-water (B) |
|---|---:|---:|
| f207 | 302 / 0 | 2112 |
| f407-soft | 302 / 0 | 2112 |
| h743-soft | 302 / 0 | 2112 |
| pynq-soft | 302 / 0 | 2104 |
| zed-soft | 302 / 0 | 2104 |

Every size on every board returned resource_limit for work, node and byte limits;
all 120 repeated parses completed without failures or stack high-water growth.
All five runs reported CLEANUP_OK and restored scratch memory. Original F407/H743
USB firmware reappeared; no OpenOCD/J-Link or serial holders remained. ZedBoard
native USB was not reconnected or enabled.

| Profile | Peripherals | Parse cycles | Discovery cycles | Work-limit cycles | Repeat mean cycles |
|---|---:|---:|---:|---:|---:|
| f207 | 16 | 1597690 | 821695 | 4623 | 1825204 |
| f207 | 64 | 15737506 | 2566414 | 4623 | 16540192 |
| f207 | 128 | 57736068 | 4896014 | 4623 | 59308930 |
| f407-soft | 16 | 1833007 | 969620 | 6189 | 2101991 |
| f407-soft | 64 | 18210835 | 3027907 | 6189 | 19159808 |
| f407-soft | 128 | 66935111 | 5775875 | 6189 | 68794290 |
| h743-soft | 16 | 1893128 | 970880 | 6493 | 2165444 |
| h743-soft | 64 | 18252348 | 3006418 | 6493 | 19207657 |
| h743-soft | 128 | 66761948 | 5728416 | 6495 | 68635470 |
| pynq-soft | 16 | 21244020 | 10505894 | 43282 | 24134441 |
| pynq-soft | 64 | 207406184 | 32939679 | 43504 | 217606866 |
| pynq-soft | 128 | 761190134 | 62862567 | 43625 | 781187053 |
| zed-soft | 16 | 20530420 | 10362118 | 46598 | 23388934 |
| zed-soft | 64 | 200612880 | 32418805 | 46573 | 210675153 |
| zed-soft | 128 | 739274230 | 62033976 | 46713 | 759073984 |

The complete per-size status, size, repetition and stack fields are retained in
evidence/hardware/*.json alongside loaded ELF hashes and raw reports. The mean
repeat measurement includes a last-path lookup; the first parse measurement does
not. Hard-float consumers are cross-linked, not separate physical floating-point
workloads. Larger descriptions show validation's documented rescanning cost;
small work budgets reject promptly. These are measured observations, not deadlines.
