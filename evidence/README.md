# Evidence scope

`baseline-ed18dad/` preserves the prior candidate's evidence unchanged. It is not
current-revision physical qualification. Current review tests, scaling and fuzz
outputs are in `review/`; current physical reports are in `hardware/` when available.
Current `qualification-inputs.json` identifies the exact core, board and firmware
sources; cross-profiles.json identifies rebuilt ELF/DTB inputs. No pass is inferred
for disconnected hardware. Release artifacts and final Git/CI identity are in dist/.

New text logs normalize checkout/toolchain prefixes and trailing whitespace only.
Attribution, copyright notices, factual failures, identifiers and numeric results
are retained. Vendor PDFs and unrelated RAM backups remain untracked.
