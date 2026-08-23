# ADR 0007: Quorum-Based Replication

## Status

Accepted

## Context

Partitioning assigns each key to an owner, but a single owner remains a
failure domain.

DistributedDB needs multiple copies of partition data and well-defined rules
for deciding when reads and writes have received enough replica responses to
succeed.

The design must tolerate replica failures without requiring every operation to
wait for every replica.

## Decision

DistributedDB will use configurable N-way replication with consistency levels
ONE, QUORUM, and ALL.

Replica placement follows the existing consistent hash ring clockwise while
selecting distinct physical nodes.

QUORUM requires:

    floor(N / 2) + 1

responses.

For the common replication factor N=3, two replicas form a quorum.

Replica values carry sequence numbers. Reads reconcile responses by selecting
the state with the highest sequence number.

Deletes are represented by versioned tombstones.

Quorum reads may synchronously repair stale replicas.

## Consequences

### Positive

- individual replica failures can be tolerated
- consistency requirements are explicit per operation
- majority reads and writes provide a clear coordination model
- stale replicas can converge through read repair
- tombstones prevent deleted values from being resurrected by older replicas
- replication semantics remain independent of network transport

### Negative

- synchronous replication increases operation cost
- ALL becomes unavailable after any replica failure
- sequence-number conflict resolution assumes a valid ordering source
- synchronous read repair increases read latency
- hinted handoff and anti-entropy are not yet implemented

## Future Work

Future features may introduce:

- RPC-backed replica communication
- hinted handoff
- background anti-entropy
- Merkle-tree comparison
- asynchronous read repair
- topology-aware replica placement
- rack and availability-zone awareness
- stronger distributed version generation
