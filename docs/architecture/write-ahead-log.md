# Write-Ahead Log

## Purpose

DistributedDB uses an append-only write-ahead log to make local mutations
recoverable after process termination or system failure.

A mutation is applied to the in-memory state only after its WAL record has
been appended and synchronized.

## Record Format

All integer fields use big-endian byte order.

| Field | Size |
|---|---:|
| Magic (`DDBW`) | 4 bytes |
| Format version | 1 byte |
| Operation | 1 byte |
| Sequence number | 8 bytes |
| Key length | 4 bytes |
| Value length | 4 bytes |
| Key | variable |
| Value | variable |
| CRC32 | 4 bytes |

Operation values:

- `1` — PUT
- `2` — DELETE

The checksum covers every byte preceding the checksum within the record.

## Durability

For each mutation:

1. construct the WAL record
2. append the record
3. flush the userspace stream
4. call `fsync`
5. mutate the in-memory state

This deliberately prioritizes durability over throughput in the initial
implementation.

Later features may introduce configurable group commit or batching after
correctness has been established and benchmarked.

## Recovery

At startup, the WAL is replayed in sequence-number order.

PUT records restore values.

DELETE records remove previously restored values.

The highest valid sequence number becomes the next sequence-number baseline.

## Torn Writes

An incomplete final record is treated as an interrupted append and ignored
during recovery.

Corruption inside a complete record is not ignored. Invalid magic, invalid
metadata, invalid operations, invalid lengths, or checksum mismatches cause
recovery to fail.

This distinction prevents known corruption from being silently accepted.

## Current Limitations

Feature 2 intentionally uses a single active WAL.

WAL segmentation, checkpoints, SSTables, log truncation, and compaction are
introduced by later storage features.
