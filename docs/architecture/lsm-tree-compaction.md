# LSM-Tree Compaction

## Purpose

DistributedDB stores recent mutations in a MemTable and flushes immutable
SSTables to disk.

Without compaction, every flush permanently increases the number of SSTables,
read amplification, duplicated key versions, and disk consumption.

Feature 4 introduces deterministic SSTable compaction.

## Selection

The initial compaction policy is deliberately simple and deterministic.

Compaction starts when at least four SSTables exist.

A compaction selects up to eight of the oldest SSTables.

This provides predictable behavior while leaving room for later leveled or
size-tiered policies.

## Merge Semantics

Selected SSTables are logically merged by key.

When multiple versions of a key exist, the entry with the highest sequence
number wins.

This removes obsolete historical versions inside the selected compaction set.

Output entries remain sorted by key because the SSTable format requires
ordered records.

## Tombstones

Tombstones are preserved during this stage of compaction.

A tombstone cannot generally be discarded merely because it is the newest
entry among the selected SSTables. An older value may still exist in an
SSTable outside the compaction set.

Dropping that tombstone would allow the deleted value to reappear.

Safe tombstone garbage collection requires stronger knowledge that no older
version remains outside the compaction scope.

## Installation

Compaction follows this order:

1. select immutable input SSTables
2. merge their logical entries
3. create the replacement SSTable
4. add the completed replacement to the active table set
5. remove the selected inputs from the active set
6. delete obsolete SSTable files

Inputs are never deleted before replacement creation succeeds.

## Recovery

SSTables are discovered from disk during startup.

The storage engine reconstructs generation state from existing tables and
replays WAL entries newer than persisted SSTable state.

Compaction therefore preserves the same restart semantics as ordinary
MemTable flushing.

## Current Policy

The initial implementation uses a bounded oldest-first compaction strategy.

Future storage-engine work can evolve this into leveled compaction,
size-tiered compaction, bloom-filter-aware planning, background scheduling,
rate limiting, and safe tombstone garbage collection without changing the
fundamental sequence-number correctness rule.
