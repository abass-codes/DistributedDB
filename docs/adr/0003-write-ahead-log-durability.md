# ADR 0003: Synchronous Write-Ahead Logging

Status: Accepted

Date: 2026-08-22

## Context

DistributedDB requires a clear local durability guarantee before implementing
higher-level storage structures or distributed replication.

## Decision

Feature 2 uses an append-only binary WAL.

Each successful mutation is appended and synchronized with `fsync` before the
corresponding in-memory mutation is considered complete.

Each WAL record contains:

- magic bytes
- format version
- operation
- monotonically increasing sequence number
- key and value lengths
- payload
- CRC32 checksum

An incomplete final record is treated as an interrupted append.

Corruption in a complete record causes recovery to fail.

## Alternatives Considered

### Text WAL

Rejected because parsing and escaping add ambiguity and unnecessary overhead.

### Native C++ Struct Serialization

Rejected because padding, alignment, compiler behavior, and host byte order
would make the on-disk representation insufficiently stable.

### Buffered Writes Without fsync

Rejected for the initial implementation because a successful mutation could
otherwise disappear after an operating-system or machine failure.

## Consequences

The initial write path favors durability and simple correctness over maximum
throughput.

The explicit binary format provides a stable foundation for future WAL
versioning.

Per-mutation `fsync` is expensive. Later performance work may introduce group
commit or configurable durability after measuring the baseline.
