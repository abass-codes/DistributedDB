# MemTable and SSTables

## Purpose

Feature 3 introduces the first immutable disk representation used by
DistributedDB's storage engine.

Writes are durably recorded in the write-ahead log before being installed in
the active MemTable.

When the MemTable reaches its configured memory threshold, its sorted contents
can be flushed into an immutable SSTable.

## MemTable

The MemTable stores the newest version of each key in sorted key order.

Each entry contains:

- key
- value
- sequence number
- tombstone state

Deletes are represented by tombstones rather than immediate physical removal.

The MemTable tracks approximate memory usage so the storage engine can make
flush decisions.

## SSTable

SSTables are immutable sorted files.

Each SSTable contains:

1. fixed header
2. sorted data records
3. sparse index
4. fixed footer

Files are named by monotonically increasing generation:

`sst-00000000000000000001.sst`

This provides deterministic ordering and makes newer tables distinguishable
from older tables.

## Integrity

Each data record contains a CRC32 checksum.

The table footer also contains a checksum over the header, data section, and
index section.

Opening an SSTable validates structural bounds, metadata, ordering, and
checksums before the table is accepted.

## Sparse Index

The writer records every Nth key in a sparse index.

Point lookup performs a binary search over the sparse index to identify the
nearest data region, then scans forward through sorted records.

This avoids requiring the entire key index to remain in memory.

## Atomic Table Creation

SSTables are written to a temporary file first.

The writer:

1. writes the complete table
2. calls `fsync`
3. closes the temporary file
4. atomically renames it to the final SSTable filename
5. synchronizes the containing directory when supported

Readers therefore never intentionally observe a partially published SSTable.

## Read Path

The storage engine resolves keys in newest-first order:

1. active MemTable
2. newest SSTable
3. progressively older SSTables

A tombstone terminates lookup and represents a deleted key.

## Relationship to the WAL

The WAL remains the durability boundary for active writes.

SSTables provide immutable persistent snapshots of sorted MemTable state.

Future storage features will introduce:

- WAL checkpoint/truncation
- multiple LSM levels
- compaction
- Bloom filters
- block caching
- manifest/version metadata

These are intentionally separated from Feature 3.
