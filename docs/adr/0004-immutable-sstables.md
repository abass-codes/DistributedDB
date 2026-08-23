# ADR 0004: Immutable Sorted String Tables

- Status: Accepted
- Date: 2026-08-22

## Context

The write-ahead log introduced in Feature 2 provides durability but is not an
efficient long-term representation for point reads, ordered data, or future
compaction.

DistributedDB requires an immutable sorted disk format that can become the
foundation of an LSM-tree.

## Decision

DistributedDB will flush sorted MemTable state into immutable SSTables.

SSTables use:

- monotonically increasing generations
- lexicographically sorted unique keys
- per-entry sequence numbers
- tombstones for deletes
- CRC32 integrity checks
- a sparse in-memory index
- atomic temporary-file publication

Point reads search the active MemTable first and immutable tables from newest
to oldest.

## Consequences

Immutable files simplify concurrent reading, recovery, validation, and future
compaction.

Write amplification and obsolete versions accumulate until compaction is
implemented.

Sparse indexing reduces memory requirements but may require a short sequential
scan after the index lookup.

The format becomes a persistent compatibility boundary and therefore requires
explicit versioning and validation.
