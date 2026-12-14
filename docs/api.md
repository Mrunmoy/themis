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
limit is resource_limit. Parsing uses fixed arrays totaling 320 bytes plus local
frames; it does not build a second tree. Structural validation rescans for
uniqueness: worst-case O(B*(N+P)+R²), bounded by the work budget plus a bounded
in-progress token scan. Resource limits do not constitute a timing deadline.

Root access is O(B) worst case (leading NOPs); property lookup is O(B) worst case,
cell access O(1), string operations O(L). Parent/sibling/next-node scans are O(B).
Path lookup is O(D*B); compatible discovery and phandle lookup may reach O(N*B)
through repeated property scans. Iterating indexed properties is O(P*B) overall.
Reg decoding is O(B); bus translation O(D*B), plus per-bus range scanning.
Provider references can cost O(A*N*B), and interrupt-parent search O(D*B) plus
phandle lookup. Queries are finite on validated blobs, but have no separate work
budget. Choose small board descriptions and measure hot paths on the target.
