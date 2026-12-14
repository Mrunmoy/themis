#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
"""Reproducible source release candidate from a clean committed tree; never publishes."""
import gzip,hashlib,json,pathlib,subprocess,io,tarfile
root=pathlib.Path(__file__).resolve().parents[1]
def git(*args):return subprocess.check_output(['git','-C',str(root),*args])
if git('status','--porcelain').strip():raise SystemExit('Commit the reviewed tree before packaging')
commit=git('rev-parse','HEAD').decode().strip();stamp=int(git('show','-s','--format=%ct','HEAD'));out=root/'dist';out.mkdir(exist_ok=True)
raw=git('archive','--format=tar','--prefix=themis-0.1.0/',commit)
# git archive embeds deterministic commit metadata; gzip timestamp is fixed.
archive=out/'themis-0.1.0-rc.tar.gz';archive.write_bytes(gzip.compress(raw,mtime=0))
manifest={'version':'0.1.0','status':'private release candidate; independent review required','commit':commit,'source_date_epoch':stamp,'archive_sha256':hashlib.sha256(archive.read_bytes()).hexdigest()}
(out/'provenance.json').write_text(json.dumps(manifest,sort_keys=True,indent=2)+'\n')
(out/'SHA256SUMS').write_text(''.join(hashlib.sha256(p.read_bytes()).hexdigest()+'  '+p.name+'\n' for p in [archive,out/'provenance.json']))
print(json.dumps(manifest))
