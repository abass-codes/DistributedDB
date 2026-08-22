# DistributedDB Architecture

DistributedDB is divided into explicit engineering domains.

## C++ Storage Layer

Responsible for persistent database internals. Feature 1 establishes only its
interface and build system. WAL, MemTables, SSTables, compaction, and indexes
arrive in later features.

## Go Distributed Layer

Responsible for node lifecycle, networking, cluster coordination, consensus,
replication, partitioning, and failure handling.

Feature 1 establishes configuration, process startup, and health behavior.

## Python Engineering Suite

Responsible for operational tooling, workload generation, chaos engineering,
benchmarking, performance analysis, and administrative automation.

## Java SDK

Provides a production-oriented JVM client interface to DistributedDB.

## TypeScript Operations Console

Provides browser-visible operational tooling and, later, cluster topology,
health, replication, shard, latency, and throughput visibility.

## Deployment

Local environments use Docker and Docker Compose.

Production deployment uses Railway only.
