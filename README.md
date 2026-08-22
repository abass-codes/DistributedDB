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

**Feature 1 — Production Project Foundation**

The repository currently provides the build, test, configuration, health,
containerization, CI, documentation, and component foundations required for
subsequent database features.

No unimplemented database capability is claimed as complete.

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
