# Qualification evidence scope

Current corrections are recorded in workspace-corrections/ and
[the corrections report](../docs/workspace-corrections.md). The optional-workspace
baseline is in workspace/ and [its report](../docs/workspace-qualification.md).

Top-level hardware/, review/, cross-profiles.json, qualification-inputs.json and
toolchains.json describe the historical R1 candidate, not the current implementation.
The superseded report is docs/r1-qualification.md.

Historical evidence remains byte-for-byte in baseline-ed18dad/, baseline-4aa4074/,
baseline-9ecfe92/ and workspace/. Historical passes do not qualify changed code.
Current logs record loaded ELF hashes and bounded scaling measurements. Final
commit, CI, archive checksums and clean extracted-package verification are in
dist/provenance.json and dist/verification.json. New ledgers identify repository
files with relative paths; historical provenance is not rewritten. No tag or
publication occurs.
