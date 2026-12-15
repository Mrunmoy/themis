# Qualification evidence scopes

Current results are the top-level hardware/, review/, cross-profiles.json,
qualification-inputs.json and toolchains.json files. Their source hashes and
loaded ELF digests must match the candidate. See docs/review-closure.md.

- baseline-ed18dad/ retains original qualification bytes.
- baseline-4aa4074/ retains the first review candidate evidence byte-for-byte.

Historical passes never qualify changed code. Logs normalize checkout/toolchain
paths only; attribution, measurements and failure/cleanup evidence are retained.
Exact final commit, archive digest, CI jobs and clean-package verification live
in the generated dist/provenance.json and dist/verification.json ledger.
