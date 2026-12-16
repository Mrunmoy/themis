# Capability matrix and limits

| Area | v0.1.0 scope |
|---|---|
| Binary format | DTSpec v0.4, format 17 or future headers declaring compatibility with 17; older formats unsupported |
| Validation | Exact DTC root metadata-name exceptions (__symbols__, __fixups__, __local_fixups__), Header bounds, disjoint blocks, alignment, zero padding, terminated names/strings, reservation overflow/overlap, exact tokens/end, nesting, property ordering, duplicate sibling/property names, phandle validity/uniqueness |
| Validation strategies | Memory-minimal rescans or explicitly sized caller-owned temporary workspace; no heap or retained index |
| Views | Root, paths, aliases, parents/children/siblings/depth-first, indexed properties |
| Discovery | Compatible lists, status, phandles |
| Values | Empty booleans, BE u32/u64, indexed 32-bit arrays, printable ASCII strings/lists, raw bytes |
| Registers | Parent address/size cells, uint64_t numeric addresses/sizes, checked extents |
| Translation | simple-bus ranges; empty identity, missing unmapped, overlapping matches ambiguous |
| Providers | Variable per-provider clock/GPIO/DMA cells, direct interrupts and interrupts-extended |
| Host | DTC compile, core validate/inspect, deterministic C++ embedding and manifests |
| Distribution | Namespaced installed CMake package; source RC archive/checksums/provenance |

Unsupported: pre-v17 headers, arbitrary-depth trees, PCI/other flagged or >64-bit
addresses, interrupt-map nexus routing, sparse null phandle-array entries,
runtime overlays/modification, alias command-line options, binding validation,
Unicode property strings, overlays containing unresolved phandles, FDT mutation.
Unknown provider specifiers remain opaque; Themis does not infer electrical or
interrupt semantics. No runtime heap, exceptions, RTTI, kernel, filesystem or
mandatory ecosystem dependency exists in the core.

Recognition of a valid DTB does not certify every binding or opaque payload.
`reg`, `ranges`, references and typed values validate their applicable encoding
when decoded. Address widths above two cells are unsupported, not truncated.
The parser permits unaligned host spans via bytewise reads; spec-compliant boot
handoff still requires an 8-byte aligned blob. Generated arrays are alignas(8).

Minimal board examples identify memory and serial register regions only. They do
not claim complete clock, pinctrl, interrupt, DMA or peripheral configuration.
Themis never initializes a peripheral or grants ownership. Hardware qualification
has no Hephaestus operation; the independently installed driver integration
remains optional future example work.
