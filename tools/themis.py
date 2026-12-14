#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
"""Standard DTC compilation, core validation and reproducible C++ embedding.
Byte-array layout derives from historical tools/dtb2cpp.py; no kernel dependency.
"""
import argparse
import hashlib
import json
import pathlib
import re
import subprocess
import tempfile

def validate(path, inspector):
    subprocess.run([inspector, str(path), '--validate'], check=True)

def embed(data, symbol='device_dtb'):
    if not re.fullmatch(r'[A-Za-z][A-Za-z0-9_]*', symbol):
        raise ValueError('symbol must be a non-reserved C++ identifier')
    keywords = set('alignas alignof and and_eq asm atomic_cancel atomic_commit atomic_noexcept auto bitand bitor bool break case catch char char8_t char16_t char32_t class compl concept const consteval constexpr constinit const_cast continue co_await co_return co_yield decltype default delete do double dynamic_cast else enum explicit export extern false float for friend goto if inline int long mutable namespace new noexcept not not_eq nullptr operator or or_eq private protected public reflexpr register reinterpret_cast requires return short signed sizeof static static_assert static_cast struct switch synchronized template this thread_local throw true try typedef typeid typename union unsigned using virtual void volatile wchar_t while xor xor_eq'.split())
    if '__' in symbol or symbol in keywords:
        raise ValueError('reserved identifier')
    rows=[', '.join(f'0x{x:02x}' for x in data[i:i+12]) for i in range(0,len(data),12)]
    return ('// Generated from validated DTB; SHA-256: '+hashlib.sha256(data).hexdigest()+
            '\n#pragma once\n#include <cstdint>\n#include <span>\nnamespace themis_assets\n{\n'+
            f'alignas(8) inline constexpr std::uint8_t {symbol}[] = {{\n    '+
            ',\n    '.join(rows)+'\n};\n}\n')

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('action',choices=['compile','validate','inspect','embed'])
    p.add_argument('input',type=pathlib.Path)
    p.add_argument('-o','--output',type=pathlib.Path)
    p.add_argument('--dtc',default='dtc')
    p.add_argument('--inspector',default='themis-inspect')
    p.add_argument('--symbol',default='device_dtb')
    p.add_argument('-i','--include',action='append',default=[])
    args=p.parse_args()
    if args.action in ('compile','embed') and args.output is None:p.error('output required')
    if args.action=='compile':
        args.output.parent.mkdir(parents=True,exist_ok=True)
        with tempfile.TemporaryDirectory() as tmp:
            dest=pathlib.Path(tmp)/'output.dtb'
            cmd=[args.dtc,'-I','dts','-O','dtb','-s','-V','17','-o',str(dest)]
            for directory in args.include:cmd+=['-i',directory]
            subprocess.run(cmd+[str(args.input)],check=True)
            validate(dest,args.inspector)
            args.output.write_bytes(dest.read_bytes())
        version=subprocess.check_output([args.dtc,'--version'],text=True).strip()
        manifest={'format':'DTB-v17','dtc':version,'sha256':hashlib.sha256(args.output.read_bytes()).hexdigest()}
        args.output.with_suffix('.dtb.json').write_text(json.dumps(manifest,sort_keys=True,indent=2)+'\n')
    elif args.action=='validate':validate(args.input,args.inspector)
    elif args.action=='inspect':subprocess.run([args.inspector,str(args.input)],check=True)
    else:
        validate(args.input,args.inspector)
        args.output.parent.mkdir(parents=True,exist_ok=True)
        args.output.write_text(embed(args.input.read_bytes(),args.symbol))
if __name__=='__main__':main()
