# Sources, attribution and development evidence

Historical source: Elysium/ms-os checkout at commit
`9ae32b8c826d7854fcff3e7eb845bcb14b21c2bb`. The historical checkout's configured
remote is `https://github.com/Mrunmoy/elysium`; no fictitious ms-os remote is used.
The approved new Elysium architecture baseline is
`685f8c38e3f8126b26e95cfaf0a6d88957341fab` and the Phase 2 architectural audit dated
14 December 2026 informed the separation boundary.

Reviewed historical `kernel/src/core/fdt.cpp`, `kernel/inc/kernel/fdt.hpp`,
`test/kernel/test_fdt.cpp`, `tools/dtgen/`, `tools/dtb2cpp.py`, its tests and
`boards/`. Retained mechanisms are bytewise big-endian decoding, iterative
flat-token traversal/subtree skipping, direct-child lookup and deterministic
12-byte C++ array rows. Replaced shallow header checks, unchecked reads and
OS-coupled API/generation with complete structural validation and independent
views. No historical or frozen ecosystem repository was modified.

`tests/historical/board.dtb` is the exact embedded fixture from the historical
parser tests, with original values retained by `test_historical.cpp`. Its legacy
reg properties omit standard cell declarations; raw cell regressions are retained
while standard reg decoding correctly rejects their two-cell tuples under 2/1
defaults. New fixtures exercise standards-compliant register translation.

Original historical code identifies SPDX MIT and
Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>; this attribution is preserved.
DTSpec excerpts are Apache-2.0 with upstream LICENSE and NOTICE preserved.
Vendor manuals are retained locally under ignored `reference/vendor/`; hashes
record the exact consulted copies without republishing vendor PDFs.

Development began with the API and DTC fixture tests linked against an empty
implementation; the recorded first run failed with unresolved methods. Functional
implementation then passed. Subsequent semantic, malformed, historical, tool,
sanitizer and fuzz regressions expanded qualification. This is development and
self-review evidence, not the independent review required before release.
