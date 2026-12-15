#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
"""Generate a separate namespace/build copy; never edit production inputs."""
from pathlib import Path
import hashlib,sys,json
root=Path(__file__).resolve().parents[2];out=Path(sys.argv[1]);out.mkdir(parents=True,exist_ok=True)
s=(root/'src/device_tree.cpp').read_text();original=s
expected=json.loads((root/'evidence/qualification-inputs.json').read_text())['src/device_tree.cpp']
assert hashlib.sha256(s.encode()).hexdigest()==expected
s=s.replace('#include "themis/device_tree.hpp"','#include "profile_tree.hpp"\n#include "metrics.hpp"')
assert '#include "metrics.hpp"' in s
s=s.replace('namespace themis','namespace profiled_themis')
def once(old,new):
 global s
 assert s.count(old)==1,(old,s.count(old));s=s.replace(old,new)
once('    *budget -= count;','    if (experiment::enabled) experiment::metrics.work[experiment::phase] += count;\n    *budget -= count;')
once('''        if (!tree.valid())
            return {{}, error::invalid_argument};''','''        if (budget && experiment::enabled) ++experiment::metrics.reads[experiment::phase];
        if (!tree.valid())
            return {{}, error::invalid_argument};''')
once('    std::size_t pos = tree.m_reservations;','    { experiment::Scope reservation_phase(experiment::reservations);\n    std::size_t pos = tree.m_reservations;')
once('    std::array<std::uint32_t, k_depth> stack{};\n    std::array<bool, k_depth> children{};', '    }\n    experiment::Scope structural_phase(experiment::structure);\n    std::array<std::uint32_t, k_depth> stack{};\n    std::array<bool, k_depth> children{};')
once('                // Compare direct siblings','                { experiment::Scope sibling_phase(experiment::siblings);\n                ++experiment::metrics.scans[experiment::siblings];\n                // Compare direct siblings')
once('''                    scan = q.value.next;
                }
            }
            stack[depth]''','''                    scan = q.value.next;
                }
                }
            }
            stack[depth]''')
once('''
            auto begin = detail_access::read(tree, stack[depth - 1], &budget);''','''
            { experiment::Scope property_phase(experiment::properties);
            ++experiment::metrics.scans[experiment::properties];
            auto begin = detail_access::read(tree, stack[depth - 1], &budget);''')
once('            auto p = detail_access::prop(t.name, t.value);','            }\n            experiment::Scope semantic_phase(experiment::semantics);\n            auto p = detail_access::prop(t.name, t.value);')
once('                // Duplicate identifiers across nodes;','                experiment::Scope phandle_phase(experiment::phandles);\n                ++experiment::metrics.scans[experiment::phandles];\n                // Duplicate identifiers across nodes;')
(out/'profile_tree.cpp').write_text(s)
(out/'profile_tree.hpp').write_text((root/'include/themis/device_tree.hpp').read_text().replace('namespace themis','namespace profiled_themis'))
(out/'input.json').write_text(json.dumps({'production_sha256':expected,'instrumented_sha256':hashlib.sha256(s.encode()).hexdigest()},indent=2)+'\n')
