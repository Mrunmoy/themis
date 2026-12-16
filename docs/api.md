# Public API contract

Include `<themis/device_tree.hpp>`; use namespace `themis`.
Every query is `noexcept`. Check `result<T>` before accessing `.value`; a failed
result's value is not a successful query. `error_name()` gives stable descriptive
labels. `not_found` terminates iteration or indicates absence; malformed,
unsupported, overflow, ambiguous and resource_limit are distinct outcomes.

## Ownership and concurrency

`device_tree::parse(span, limits)` validates before returning a usable view.
The span may include trailing bytes beyond `totalsize`; `bytes()` returns only
the DTB. The entire supplied span is subject to `max_bytes`.
The caller owns all bytes and must keep them alive and immutable. Copying any
view does not copy or extend the lifetime of the blob. A node stores its own tree
metadata, so destruction of the original `device_tree` object is harmless when
the backing bytes remain valid. Concurrent reads share no mutable caches.
Changing the blob after validation invalidates all safety guarantees.

Default views are invalid. Empty name/bytes accessors on invalid views are benign;
`boot_cpu_id()` returns zero on an invalid tree, so check `valid()` first. All
fallible navigation and decoding return explicit results. The core allocates no
memory and makes no OS calls. A freestanding implementation supplies compiler
runtime arithmetic and the ordinary byte/string primitives required by its
standard-library implementation; the qualification firmware demonstrates these.

## Tree and node navigation

- `root()`, `find("/absolute/path")`, `alias("serial0")`.
- `resolve_phandle(value)`, `find_compatible(string, occurrence)` and
  `reservation(index)`; `boot_cpu_id()` exposes the header field.
- `name()`, `base_name()`, `unit_address()`; `parent()`, `first_child()`,
  `next_sibling()`, `next_node()` in depth-first order.
- `property(name)` and `property_at(index)` expose property iteration.
- `compatible(string)` matches a whole entry. `available()` recognizes absent,
  `okay`, `ok`, disabled/reserved/fail/fail-*; unknown statuses are unsupported.

A path component may omit the unit address only when it identifies exactly one
child; multiple matches are ambiguous. Relative paths and trailing slash are
invalid. An alias value must be an absolute node path, without options.

## Typed properties

`name()` and `bytes()` borrow raw data. `boolean()` accepts only an empty payload;
absence is reported by property lookup. `u32()` and `u64()` require exactly four
or eight bytes, respectively. `cell_count()` validates divisibility by four and
`cell(index)` decodes integer arrays without alignment assumptions.
`string()` requires exactly one printable ASCII NUL-terminated string;
`string_count()`, `string_at(index)` and `contains_string()` handle lists.
Arbitrary binary properties remain opaque until a decoder is requested.

`address_cells()` and `size_cells()` describe children, with standard defaults
2/1. `reg(index)` uses the immediate parent's counts; zero-to-two-cell integers
fit uint64_t. `translated_reg(index)` walks simple-bus `ranges`, checking complete
extent containment and arithmetic. It returns unmapped for missing ranges and
unsupported for bus-specific encodings needing a binding decoder.

`reference(property, provider_cells_property, index)` resolves a packed
phandle-array using each provider's declared argument count. `clock`, `gpio`,
`dma` and `interrupt` are convenience wrappers. Returned `provider_reference`
contains a provider node and a borrowed `arguments` property view. Interpret
those cells using the provider's binding, never a universal GPIO/IRQ layout.
`interrupts-extended` takes precedence over `interrupts`; interrupt nexus maps
are explicitly unsupported.

## Bounds and computational cost

Let B be blob bytes, N nodes, P properties, D depth, R reservations, A reference
entries and L a property's bytes. Parse defaults: B <= 16 MiB, N <= 4096, D <= 64,
64 MiB of charged scan work. Depth limits cannot exceed 64. Exceeding a configured
limit is resource_limit. Memory-minimal parsing uses fixed arrays totaling 320 bytes
plus local frames; it does not build a second tree. That strategy rescans for
uniqueness: worst-case O(B*(N+P)+R²), bounded by the work budget with name bytes charged before access and payloads charged before typed decoding. Resource limits do not constitute a timing deadline.

Root access is O(B) worst case (leading NOPs); property lookup is O(B) worst case,
cell access O(1), string operations O(L). Parent/sibling/next-node scans are O(B).
Path lookup is O(D*B); compatible discovery and phandle lookup are O(B)
through sequential token/property scans. Iterating indexed properties is O(P*B) overall.
Reg decoding is O(B); bus translation O(D*B), plus per-bus range scanning.
Provider references can cost O(A*B), and interrupt-parent graph traversal O(N*B), including cycle detection. Queries are finite on validated blobs, but have no separate work
budget. Choose small board descriptions and measure hot paths on the target.

## Reviewed interrupt-parent semantics

DTSpec v0.4 §2.4 defines a logical interrupt graph. At each node, take its
explicit interrupt-parent edge if present; otherwise take its structural parent.
Continue through intermediate nodes until the first #interrupt-cells domain,
not merely until the first explicit edge. Stop at the immediate controller even
when that controller itself cascades upstream. Cycles and dangling/ill-shaped
parent references are malformed. A controller marker must have an empty value.
Domains with interrupt-map routing remain unsupported; they are never silently
flattened into a direct-controller reference. Extended tuples keep precedence.

## Property string policy

DTSpec v0.4 §2.2.4 describes printable, NUL-terminated strings without mandating
an ASCII-only encoding. Themis deliberately supports printable ASCII bytes
0x20–0x7e plus NUL terminators, without locale/Unicode tables. This is a supported
subset, not a claim that the specification forbids every non-ASCII encoding.
Tabs, newlines, DEL and unterminated values fail string decoding. Empty strings
and empty entries within a generic string list are accepted; a zero-byte payload
is not a terminated string. Compatible additionally requires nonempty entries.
Parse applies this subset to compatible/model/status/device_type; other payloads
remain opaque, and bytes() exposes non-ASCII/binary data unchanged.

## Address extents and names

Reg and ranges support numeric 0-, 1- and 2-cell addresses (maximum 0,
UINT32_MAX and UINT64_MAX respectively). Reservations use the 64-bit maximum.
Every nonempty extent must have a representable last byte, checked by subtraction
without forming an exclusive end. Ending exactly at UINT64_MAX is valid. Empty
extents still require a representable address. Range child/host extents and each
translated region, including identity mappings and the root, obey this rule;
violations return overflow. Unsupported widths remain unsupported.
Ordinary node base names start with an ASCII letter under DTSpec v0.4 §2.2.1;
the unnamed root and the DTC metadata names below are exceptions. Property-name
rules are unchanged.

Interrupt domains with cells but neither a controller marker nor interrupt-map
are malformed. Both interrupt convenience paths reject zero interrupt cells as
malformed: there is no supported zero-cell interrupt specifier. Interrupt-map
routing remains unsupported. Generic reference() still supports zero argument
cells for other bindings; no public signature or view layout changed.

## DTC metadata-node compatibility

Exactly __symbols__, __fixups__ and __local_fixups__ are accepted as direct root
children despite their leading underscores. This follows DTC's metadata convention,
including base DTBs compiled with dtc -@. Names remain case-sensitive and must
match completely: misspellings, arbitrary underscore prefixes, unit-address
suffixes and use of these exceptional names below another node are rejected.
All other structural/property validation still applies. The metadata remains
borrowed data available through the ordinary node/property API; Themis does not
resolve fixups, apply overlays, mutate a DTB or certify an overlay payload.
This name compatibility does not expand runtime overlay support.

Reference: [DTC object-format documentation, §3](https://android.googlesource.com/platform/external/dtc/+/refs/heads/master/Documentation/dt-object-internal.txt),
consulted blob 624aa43bd511dfa594699c546458d87e8ffe61b8.

## DTS labels and generated symbol names

DTS source labels and runtime node names are distinct. DTC may accept labels
longer than 31 characters, but dtc -@ emits each exported label as a property
name in the root __symbols__ node. Themis enforces [DTSpec v0.4 §2.2.4.1](../reference/devicetree-v0.4-basics.rst)'s
1–31-character property-name limit there as everywhere else. Consequently a
32-character exported label causes the generated DTB to be rejected as malformed,
even though DTC compiled it successfully. Keep exported labels at most 31
characters; omit symbol generation only when the consuming workflow does not
require it. The metadata-node exception does not relax property-name validation.
The separate 31-character ordinary node-base-name limit excludes the unit address.

## Optional validation workspace

`parse(bytes, limits)` retains memory-minimal validation with duplicate rescans.
For larger trees, `workspace_words(bytes, limits)` reports the required number of
`std::uint32_t` elements for `parse_with_workspace(bytes, workspace, limits)`.
The named entry point preserves source compatibility, including `parse(bytes, {})`.

```cpp
auto required = themis::device_tree::workspace_words(blob);
// scratch is caller-owned live uint32_t storage, e.g. a statically sized array.
if (!required || required.value > scratch.size()) {
    // Handle sizing failure or arrange sufficient caller-owned capacity.
} else {
    auto parsed = themis::device_tree::parse_with_workspace(
        blob, std::span(scratch).first(required.value));
    // scratch may be reused immediately, including while parsed.value is alive.
}
```

The exact sizing contract is `2*N + 2*H + P` words (four bytes each): `N` is the
number of non-root nodes; `H` counts `phandle` and `linux,phandle` properties,
including both when present on one node; `P` is the maximum number of properties
in any one node. Node and phandle records each occupy eight bytes, using 32-bit
DTB structure offsets. The four-byte property-offset buffer is reused at each
node. There is no allocation or retained index, and the resulting borrowed views
and queries are identical to those returned by `parse`.

Sizing checks structure and resource limits but does **not** establish semantic
validity or uniqueness. Keep the input unchanged between sizing and parsing.
The internal record writer also rejects capacity exhaustion before either word
of a record is written. This defensive check does not permit concurrent DTB
mutation: the immutable-input contract remains in force.
Scratch must be exclusively writable for the duration of the call; concurrent
parses require disjoint scratch spans. It must contain live `uint32_t` objects
and must not overlap
any byte of the supplied DTB span. Overlap returns `invalid_argument`. Scratch
contents are unspecified after a call. Insufficient capacity returns the appended
`insufficient_workspace` error; the parser never falls back to rescanning.
Even an empty scratch span is valid when the sizing result is zero.

Each API call has its own `max_work` allowance. Accelerated parsing charges its
survey, key collection, exact comparisons, nonrecursive heapsort movements and
final shared validation against one cumulative allowance. Equal numerical limits
need not exhaust at the same point because the strategies do different work.
With sufficient work, node/depth/byte limits and scratch capacity, both strategies
return the same validation status, including mixed-error precedence. Resource or
workspace exhaustion can precede a later input error. Neither strategy imposes a
wall-clock deadline. Sizing is an additional call; its cost is not included in a
subsequent parse call's budget or timing.

Duplicate validation changes from repeated scans to bounded sorting: approximately
`O(N log N + H log H + sum(P_i log P_i))` exact key comparisons plus linear walks.
String-comparison cost is charged per examined byte. Reservation-overlap checking
retains its existing bounded quadratic scan. Temporary memory and stack costs,
measurements and deployment caveats are recorded in the workspace qualification
report; accelerated parsing does not accelerate later discovery queries.
