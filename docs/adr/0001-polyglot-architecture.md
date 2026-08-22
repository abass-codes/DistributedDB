# ADR 0001: Polyglot Architecture

Status: Accepted

Date: 2026-08-22

## Context

DistributedDB is a systems-engineering project covering both database internals
and distributed coordination.

## Decision

The project uses:

- C++ for storage-engine and performance-sensitive internals.
- Go for distributed coordination, networking, consensus, replication, and sharding.
- Python for operational tooling, chaos engineering, workloads, benchmarking, and analysis.
- Java for the production client SDK.
- TypeScript/JavaScript for the operational web interface.

Language boundaries must remain explicit and narrow.

Languages will not be introduced solely to increase language diversity.

## Consequences

The architecture provides meaningful engineering experience across multiple
production ecosystems and creates realistic component boundaries.

It also increases build, packaging, testing, deployment, and debugging
complexity. Cross-language contracts therefore require explicit documentation
and integration testing.
