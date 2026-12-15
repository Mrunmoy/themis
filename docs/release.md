# Private release-candidate procedure

1. Run `scripts/build.sh`, sanitizer tests, bounded fuzzing and
   `python3 scripts/cross.py` with the qualification toolchains on PATH.
2. Review `docs/qualification.md` and raw evidence; hardware runs require
   exclusive ownership of the explicitly identified development probes.
3. Commit the reviewed tree. Run `python3 scripts/package.py` twice and compare
   `dist/SHA256SUMS`; the package script refuses a dirty checkout.
4. Extract the source archive outside this repository, configure/build/test it,
   install it, and build `examples/consumer` against that installation.
5. Independent review and explicit owner approval are required before making the
   repository public, publishing a release, or creating public package entries.

The script produces a deterministic source RC archive, checksum file and provenance
manifest anchored to the exact Git commit. It does not upload, tag or publish.
Compiler versions, installed profiles, firmware hashes and physical results are
recorded separately in `evidence/`. Binary libraries must be rebuilt for the
consumer's architecture/ABI; the source artifact is the portable distribution.

CI performs host GCC/Clang tests and ASan/UBSan, a bounded Clang fuzz campaign and
all eight independent ARM installed-consumer links. Physical qualification is
manual and is never silently inferred from CI. Host ASan non-PIE/LSan-disabled
and TSan ASLR workarounds used on the development machine are environment-specific;
standard CI should use its native sanitizer configuration.

For the reviewed candidate, use `docs/review-resolution.md` as the current report.
The original report and evidence are explicitly marked as the ed18dad baseline.
Disconnected hardware must remain pending in the verification ledger; a prior
binary's pass is not a substitute for final-revision qualification.
