# ADR 0005: LSM-Tree Compaction Strategy

## Status

Accepted

## Context

Immutable SSTables simplify persistence and crash recovery but continuously
accumulate as MemTables are flushed.

Unbounded SSTable growth increases read amplification, disk usage, and the
number of obsolete versions retained on disk.

DistributedDB therefore requires compaction.

## Decision

Feature 4 uses deterministic bounded oldest-first compaction.

Compaction begins when four SSTables are present and selects at most eight
tables.

For duplicate keys, the entry with the greatest sequence number wins.

Tombstones are retained because an older value may exist outside the selected
compaction set.

A replacement SSTable must be successfully created before obsolete input
tables are removed.

## Consequences

Benefits:

- bounded SSTable accumulation
- obsolete versions are removed
- read amplification is reduced
- compaction behavior is deterministic
- crash safety is easier to reason about
- future compaction policies can reuse the merge semantics

Tradeoffs:

- compaction currently runs synchronously
- oldest-first selection is not workload adaptive
- tombstones may remain on disk longer than necessary
- there are no explicit LSM levels yet

These limitations are intentional for the first production-correct
compaction implementation.
