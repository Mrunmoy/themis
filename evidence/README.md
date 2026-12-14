# Qualification evidence

Logs are actual tool/test outputs. Checkout and Nix-store path prefixes are
normalized to `<checkout>` and `<toolchain>` for portability; numeric results,
errors, compiler versions, serial identities and test outcomes are retained.

`hardware/*-report.bin` contains only the11-word Themis result structure; it is
not a dump of unrelated firmware or RAM. RAM backups remain outside version
control under ignored build directories. `cross-profiles.json` hashes complete
qualification executables and their DTBs. `qualification-inputs.json` hashes
core/header/firmware/board inputs; use the package provenance for final commit ID.

Final passing per-board logs supersede earlier failed attempts. The operational
failures and recovery steps remain explicitly described in the qualification
report. Measured cycles are workload-specific, not worst-case bounds.
