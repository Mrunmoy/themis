# Themis v0.1.0 design

Status: implementation contract, 14 December 2026.

## Scope and sources

DeviceTree Specification v0.4, tag commit
`112f53cc57e5931f1503dfcaa1644caf15362c30`, chapters 2 (properties,
addressing, interrupt references), 3 (aliases) and 5 (binary format), is the
normative source. Use DTC, not a second DTS compiler. Binding-specific layouts
remain opaque cell spans. Runtime overlays and mutable trees are excluded.

Historical reference: ms-os `9ae32b8c826d7854fcff3e7eb845bcb14b21c2bb`,
`kernel/src/core/fdt.cpp`, `kernel/inc/kernel/fdt.hpp`, `test/kernel/test_fdt.cpp`,
`tools/dtgen/`, `tools/dtb2cpp.py` and its tests, and `boards/`.
Preserve byte-wise big-endian decoding, iterative subtree skipping, direct-child
path/property scans, and deterministic byte-array embedding. Replace unchecked
string/offset handling and shallow validation. Retain the historical behavioral
regressions through the new API. Historical YAML/HAL-code generation and
OS-specific board properties are not part of the new format.

## Public model

`device_tree::parse(span<const uint8_t>, validation_limits)` returns a
`result<device_tree>`. Success means the entire binary structure has been
validated, including bounded strings and phandle uniqueness. Failed results
contain invalid empty views. `node_view` stores a small copy of tree metadata
and its structure offset; it does not borrow the device_tree object itself.
`property_view` borrows its name and value bytes. All views borrow immutable
caller-owned DTB memory; that memory must remain alive and unchanged for every
view and concurrent query. No cached mutable state, allocation, recursion,
exceptions, RTTI, kernel or filesystem dependency exists in core.

Use standard span/string_view and explicit result/status. Invalid default views
return invalid_argument; normal iteration exhaustion returns not_found. Optional
property absence is not conflated with malformed typed data. No public factory
accepts raw node offsets. Methods are noexcept. Hardware operations are excluded.

## Validation

Accept format 17 and later headers declaring compatibility with 17; explicitly
reject older versions. Read all multibyte data byte-wise, so the caller span need
not have aligned host addresses. Enforce DTB-relative 8-byte reservation and
4-byte structure alignment. Verify disjoint bounded blocks, reservation
termination/nonoverlap/overflow, exact structure termination, root identity,
node nesting, property-before-child order, duplicate properties/siblings,
name and string bounds, zero token padding, and valid unique phandles (including
consistent legacy linux,phandle). Unknown property payloads are opaque; recognized
string/cell properties are checked and typed decoders validate their entire values.

Validation has configurable byte/node/work limits and a maximum nesting depth
of 64. Exceeding a configured limit is resource_limit, not malformed input.
A fixed 64-entry validation stack is temporary traversal state, not a tree copy.
The default memory-minimal strategy detects duplicates with rescans. Optional
caller-provided temporary workspace uses exact-key, nonrecursive sorting; see
[the workspace design](validation-workspace-design.md). Both strategies share
structural parsing and semantic validation. No index survives the parse call.
Work accounting bounds validation. The default strategy is O(B*N) in worst case
plus reservation comparisons, with constant auxiliary storage. Queries are
bounded by the validated blob and do not recurse. Document per-operation costs.

## Addressing and references

Decode numeric address/size fields of zero to two cells into uint64_t; reject
wider encodings with unsupported instead of truncating. Counts are taken from
the immediate parent, using standard defaults 2/1, not inherited. Validate tuple
length before returning any reg/ranges item. Translate through each ancestor:
empty ranges means identity, missing ranges means no mapping. Range containment
must cover the entire requested extent, and all additions are checked. Generic
translation is supported only for simple-bus ancestors; PCI/other bus-specific
flags require a binding decoder and return unsupported.

Generic phandle-array access returns provider node plus opaque argument cells
using the named provider #*-cells property. Clock/GPIO/DMA wrappers use that
mechanism. Interrupts-extended takes precedence; interrupts uses inherited
interrupt-parent or the structural interrupt parent. Interrupt-map nexus routing
is explicitly unsupported, never treated as a direct controller reference.

## Tests and distribution

Tests precede implementation: DTC-generated fixtures, historical behavior,
malformed mutations, byte truncations, independent libfdt comparison where
available, concurrent immutable reads, allocation/symbol checks, sanitizers and
bounded libFuzzer runs. Separate installed consumer, freestanding soft/hard-float
cross-link profiles and standalone RAM-loaded hardware qualification preserve
unrelated flash/storage. No hardware result exists until a recorded run completes.

CMake target themis::themis, optional host CLI, Python DTC/embedding front end,
reproducible packages with SHA-256/provenance, private repository and no release
publication before review. Build inputs must not use sibling source includes.

## Independent review corrections (15 December 2026)

Interrupt parent discovery now follows logical graph edges through intermediate
nodes and detects cycles with constant-space Brent traversal. Controller marker
shape is checked for ordinary and extended interrupts. The fixed public view
layout and API signatures are unchanged. Name scanning now consumes validation
work before each byte read; payload and padding costs are charged before use.
The budget measures charged scan work, not wall-clock time or exact instructions.
See review-resolution.md for scaling measurements and input-cap recommendations.

## Second independent review corrections

Use a single subtraction-based last-byte extent predicate for reservations, reg,
identity and nonempty ranges, including child and parent widths and the root.
Zero-length extents require a representable address; a zero-cell address space
has maximum address zero. Nonempty extents may end at UINT64_MAX. Node base names
start with ASCII letters. Interrupt domains without a controller/map are malformed;
zero interrupt cells are malformed on both convenience paths. Generic provider
references retain zero-cell support. No public signatures or view state change.
Tests precede these corrections; expand fuzz entry points and generated CI seeds,
archive-compatible hygiene, and loaded-ELF traceability before requalification.

## R1 metadata compatibility and bounded physical scaling

Permit exactly __symbols__, __fixups__ and __local_fixups__ as root children,
following DTC metadata conventions. Other names retain alphabetic starts; no
overlay application or fixup interpretation is added. Test a labelled base DTB
compiled with dtc -@, its symbol/phandle lookups, and explicit 32-bit root extents.
Physical firmware embeds this generated DTB and bounded 16/64/128-device SoC
fixtures. Measure parse/discovery cycles, work-limit rejection, repeated immutable
parsing and cumulative stack high-water; retain approved RAM bounds and cleanup.
