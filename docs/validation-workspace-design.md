# Optional temporary validation workspace

The existing `parse(bytes, limits)` remains the memory-minimal strategy. Add
`workspace_words(bytes, limits)` and `parse_with_workspace(bytes, span<uint32_t>,
limits)` as named entry points, avoiding ambiguity for existing `parse(bytes, {})`
calls. Append `insufficient_workspace` to the error enumeration, preserving all
existing numeric values. No view layout or query behaviour changes.

Sizing performs the same bounded structural traversal without duplicate rescans
or semantic checks. It returns an exact count of uint32_t elements, not bytes:
`2 * non_root_nodes + 2 * phandle_properties + maximum_properties_in_one_node`.
Both phandle spellings count separately. A successful sizing result is not proof
that the DTB is valid. The caller must keep the blob immutable between calls.
Scratch must be live, writable uint32_t objects, disjoint from the DTB. No scratch
reference survives parsing. Insufficient capacity is an explicit error, never a
request to fall back. Sizing and parsing each receive their own work limit;
accelerated parsing includes its own survey, collection, sorting and shared
validation in one cumulative work budget.

One shared parser handles headers, reservations, structural grammar, names,
semantics and error ordering. A bounded survey identifies a safely decoded token
prefix even if malformed structure follows. Exact duplicate checks over that
prefix produce the earliest duplicate failure and its validation phase. The
shared parser then consumes that summary at the same point where the minimal
strategy performs its rescan. This preserves errors when an earlier duplicate
precedes a later malformed token or semantic error. No second full parser is
introduced. Exhausted budgets/capacity may differ; with sufficient resources the
strategies must return the same status and equivalent borrowed views.

Node records contain parent and node structure offsets; phandle records contain
owner-node and property structure offsets. Each is two 32-bit words (8 bytes).
Property offsets use one word and are sorted/checked when the node's contiguous
property block ends, then reused. Exact key comparisons use bytes in the DTB;
nonrecursive heapsort bounds comparisons without hash collision behaviour.
Every traversal, comparison and record movement consumes work budget. Only the
first failure summary remains after sorting; no permanent index is retained.

Tests precede implementation: exact capacity and one-word shortage, legacy call
compatibility, workspace reuse/lifetime/overlap, valid-view equivalence, structural
and semantic mutations, duplicate nodes/properties/phandles, phandle aliases,
multi-error precedence, resource exhaustion and fuzzed differential outcomes.
Performance and hardware instrumentation live separately from production code.
