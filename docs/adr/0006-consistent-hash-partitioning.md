# ADR 0006: Consistent-Hash Partitioning

## Status

Accepted

## Context

DistributedDB requires a deterministic way to assign keys to physical storage
nodes.

A modulo-based scheme such as:

`hash(key) % node_count`

would cause a large fraction of the keyspace to move whenever the number of
nodes changes.

That behavior makes horizontal scaling and node replacement unnecessarily
expensive.

## Decision

DistributedDB will use a consistent-hash ring with virtual nodes.

Physical nodes are identified by stable node IDs.

Each physical node receives a configurable number of deterministic virtual
tokens.

Keys and virtual-node identifiers are mapped into the same 64-bit hash space.

The first clockwise token owns a key.

The initial stable hash algorithm is FNV-1a 64-bit.

The initial default is 128 virtual nodes per physical node.

## Consequences

### Positive

- membership changes move only part of the keyspace
- placement is deterministic
- routing does not require a central lookup table for every key
- virtual nodes improve ownership balance
- placement can be tested independently of networking
- the model supports later replica placement

### Negative

- ring metadata must be maintained consistently
- hash and token-generation rules become compatibility-sensitive
- virtual nodes increase ring metadata
- membership changes still require physical data migration
- consistent hashing alone does not solve replication or consensus

## Future Work

Later features will add cluster membership, replication, failure handling,
physical partition transfer, and distributed request routing.
