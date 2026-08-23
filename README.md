# DistributedDB

DistributedDB is a production-oriented distributed database implemented as a
polyglot systems-engineering project.

The project is built incrementally from database fundamentals rather than
wrapping an existing database.

## Technology Responsibilities

- **C++** — storage engine and performance-sensitive database internals
- **Go** — distributed coordination, networking, consensus, replication, and sharding
- **Python** — operations, chaos engineering, workloads, benchmarking, and analysis
- **Java** — production client SDK
- **TypeScript/JavaScript** — operations console

## Current Status

**Feature 2 — Storage Engine & Write-Ahead Log**

The repository now includes the production project foundation plus the
first persistent database subsystem: a C++ storage engine backed by a
checksummed binary write-ahead log.

Feature 2 provides durable PUT and DELETE operations, synchronous WAL
persistence, sequence numbers, recovery through log replay, truncated-tail
handling, and corruption detection.

MemTables, SSTables, LSM compaction, replication, and other later capabilities
are not yet claimed as complete.

## Repository

- `cmd/` — Go executables
- `internal/` — Go internal packages
- `storage/` — C++ storage layer
- `python/` — Python engineering suite
- `sdk/java/` — Java client SDK
- `web/` — TypeScript operations console
- `api/` — shared protocol definitions
- `configs/` — configuration assets
- `deployments/` — deployment assets
- `docs/` — architecture, ADRs, development, and operations documentation
- `tests/` — integration testing
- `benchmarks/` — performance engineering

## Quick Start

Run all local verification:

    make check

Run the node:

    go run ./cmd/node

Health check:

    curl http://localhost:8080/health

Container environment:

    make docker-up

## Production

Railway is the sole production deployment target.

Actual production deployment is introduced in Feature 15.

## License

MIT

## Storage Architecture

DistributedDB's local storage layer now includes:

- append-only write-ahead logging
- CRC32 integrity validation
- crash recovery
- sorted MemTables
- tombstone-based deletes
- immutable SSTables
- sparse SSTable indexing
- atomic SSTable publication
- corruption detection
- storage benchmarks

The storage architecture is documented under `docs/architecture/`.

## LSM-Tree Compaction

DistributedDB now includes deterministic SSTable compaction that merges
obsolete key versions, preserves deletion tombstones, bounds SSTable
accumulation, and safely installs replacement tables before deleting
compacted inputs.

See `docs/architecture/lsm-tree-compaction.md` for the storage design.

## Partitioning

DistributedDB uses deterministic consistent hashing to map keys onto physical
storage nodes.

The partitioning layer includes:

- stable 64-bit key hashing
- virtual nodes
- deterministic ring construction
- key-to-node routing
- membership-aware ownership changes
- rebalance planning
- distribution regression tests
- partition-routing benchmarks

See
`docs/architecture/partitioning-consistent-hashing.md`
and
`docs/adr/0006-consistent-hash-partitioning.md`.

### Replication and Quorum Consistency

DistributedDB supports replicated partition ownership and configurable
consistency levels.

Feature 6 includes:

- deterministic replica placement over the consistent hash ring
- configurable replication factors
- ONE, QUORUM, and ALL consistency levels
- replicated writes and tombstone deletes
- sequence-based replica reconciliation
- quorum reads
- synchronous read repair
- replica failure handling
- explicit consistency-unavailable errors
- replication failure and integration tests
- replication performance benchmarking

See `docs/architecture/replication-quorum.md` and
`docs/adr/0007-quorum-replication.md`.
