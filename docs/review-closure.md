> Historical closure for `9ecfe92ea26e51193fea442600b6403badd49036`.
> Superseded by [R1 qualification](r1-qualification.md). Physical evidence is
> preserved under `evidence/baseline-9ecfe92/` and does not qualify changed code.

# Themis v0.1.0 — second review closure

Reviewed candidate: `4aa407440f37402406129a320825c2bbcbfeaa08`.
Private, untagged release candidate; no publication authorized or performed.
The final commit/archive identity is in `dist/provenance.json`; exact-commit CI
and independent archive-consumer results are in `dist/verification.json`.

## Review input scope

The supplied independent code review was read in full (report SHA-256
`20b0a606207821f5d15d1186fea6dae65ecd122c037c4092599ea206d1cb69ea`).
The owner reported a separate distribution/reproducibility approval and listed
its qualification improvements. Those requested improvements are addressed below.
The second full report was not supplied to this pass; its detailed contents have
not been independently checked here. No claim of reading that report is made.

## F1 — address-width containment: fixed

A shared `extent_fits` predicate checks the last byte using subtraction:
address <= maximum and (size == 0 or size - 1 <= maximum - address).
Register regions, both child and host range extents, identity mappings, translated
regions and root results now obey their 0-/1-/2-cell address width. A range entry
crossing its bus width returns overflow even if only a subset would be selected.
Addition of a translation offset is safe because the host extent was checked and
the offset is strictly within that extent. No exclusive end is constructed.
Tests cover 32-bit intermediate mapping overflow, child overflow, direct root
width overflow, exact 32-bit boundaries, identity narrowing, zero-cell extents,
empty extents and 64-bit boundaries. The shared extent suite also runs on hardware.

## F2 — final 64-bit byte: fixed

The same predicate accepts nonempty regions and reservations ending at UINT64_MAX,
and rejects a one-byte excess. Tests cover direct registers, translated ranges,
reservation acceptance/rejection and zero-length extents. There is no exclusive-end
restriction. Numeric widths above two cells remain unsupported.

## F3 — node-name first character: fixed

Non-root node base names must begin with an ASCII letter, matching DTSpec v0.4
§2.2.1. Tests reject digit/punctuation prefixes and accept both cases at alphabetic
endpoints. The unnamed root and property-name rules remain unchanged.

## F4 — interrupt-domain error classification: fixed

A domain with #interrupt-cells but neither interrupt-controller nor interrupt-map
is malformed on both ordinary and extended paths. The tests include both forms.
Existing nexus fixtures still return unsupported; controller marker shape and
missing-cell validation remain enforced.

## F5 — zero interrupt cells: fixed

Both interrupt convenience paths reject zero interrupt cells as malformed. This
explicit supported-subset rule is documented in api.md and covered by ordinary
and extended fixtures. Generic reference() keeps zero-argument provider support
for bindings that permit it. Public API signatures and view layouts are unchanged.

## F6 — fuzz breadth and seeds: fixed

The harness now exercises find, alias, resolve_phandle, find_compatible,
reservations, generic reset/power-domain/interrupt references, string_count and
contains_string, alongside the previous decoders. Property-derived strings and
phandles exercise successful and unsuccessful lookup paths. Sibling-parent
consistency is checked. All admitted nodes are visited (up to the configured 128,
instead of a separate 32-node cap); properties are bounded by input size.

Local and CI runs use the same corpus generator: historical DTB, main fixture,
review fixture, extent fixture and all five board descriptions compiled by DTC.
Admission remains capped at 64 KiB, 128 nodes, depth 32 and 200000 work units;
fuzz campaigns are bounded and are not a proof of exhaustive coverage.
The expanded local ASan/UBSan campaign completed 92110 executions in 61 seconds
without a crash, timeout or sanitizer finding. CI repeats a bounded campaign.

## Qualification and hygiene improvements

- Both hardware runners record LOADED_ELF_SHA256 in logs and loaded_elf_sha256 in
  JSON. Each value was checked against the actual loaded file and cross-profile
  evidence. Existing RAM backup/restoration and identity guards remain intact.
- Hygiene uses Git-tracked inventory in checkouts, and a recursive source scan
  when extracted without Git metadata. Generated build/dist/vendor/cache outputs
  are excluded from archive-mode scans after testing. Positive/negative tests
  exercise both modes. CTest and CI run hygiene explicitly.
- All 68 evidence files from the reviewed candidate were retained byte-for-byte:
  original baseline-ed18dad/ remains in place and the newer evidence is archived
  under baseline-4aa4074/. Historical documents carry prominent scope labels.
  Only top-level current evidence qualifies this implementation.
- Legitimate copyright, authorship, licensing, specification attribution and
  factual measurements remain intact. Public headers are unchanged. Core symbol
  inspection found no allocation, exception, RTTI or OS runtime dependency.
- The red extent/interrupt tests and red archive-hygiene regression were recorded
  before implementation; their passing replacements are part of the final suite.

## Current test results

Twelve CTest groups pass natively and under ASan/UBSan. TSan passes concurrent
readers plus review and extent regressions. Local sanitizer workarounds remain
non-PIE ASan with leak detection disabled and ASLR-disabled TSan; CI uses standard
host configurations. Native installation/consumer and all eight ARM installed
consumer profiles build. Final archive extraction and exact-commit remote CI
results are recorded in the generated verification ledger after commit.

| Approved board | Checks / failures | Parse cycles | Mean query cycles | Stack high-water |
|---|---:|---:|---:|---:|
| F207 / J-Link 69656876 | 264 / 0 | 464177 | 202950 | 1824 B |
| F407 / CMSIS-DAP 0552 | 264 / 0 | 526860 | 240886 | 1824 B |
| H743 / CMSIS-DAP 1029 | 264 / 0 | 430790 | 168577 | 1824 B |
| PYNQ-Z2 / FT2232 1234-tul | 264 / 0 | 6370009 | 2850764 | 1816 B |
| ZedBoard / FT232H 210248452198 | 264 / 0 | 6169765 | 2741691 | 1816 B |

ZedBoard JTAG was discovered connected and its target/boot-vector guard passed.
Native USB was not reconnected or enabled. All five runs reported CLEANUP_OK;
scratch RAM was restored and original firmware restarted. Original F407/H743 USB
firmware reappeared; no debugger/serial holders remained. Measurements include
assertion/query overhead and are not clock-normalized WCET claims. ARM views
remain 28/32/16 bytes. Hard-float profiles are linked, not separate physical
floating-point workloads.

Remaining supported-subset limitations: printable ASCII strings, no interrupt-map
routing, no wider-than-64-bit numeric or bus-specific PCI addresses, no runtime
overlays, and no per-query cancellation/deadline guarantee. Release still requires
explicit owner approval; no tag or public release is created by this work.
