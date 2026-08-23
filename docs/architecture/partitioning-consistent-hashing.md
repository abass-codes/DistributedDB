# Partitioning and Consistent Hashing

## Purpose

DistributedDB partitions keys across storage nodes using a deterministic
consistent-hash ring.

Partitioning is separated from storage and network transport so placement
logic can be tested independently from replication and cluster communication.

## Stable Hashing

Persistent placement must not depend on implementation-defined language hash
functions.

DistributedDB therefore defines a stable 64-bit hash function for partition
placement.

The initial implementation uses FNV-1a 64-bit.

This choice prioritizes:

- deterministic behavior
- portability
- simple implementation
- reproducible testing

The hash function is part of the partition-placement contract and must not be
changed casually after persisted or replicated data depends on it.

## Consistent Hash Ring

Each physical node owns multiple positions on a 64-bit logical ring.

Keys are hashed into the same space.

A key is assigned to the first token whose value is greater than or equal to
the key hash.

If no token exists after the key hash, lookup wraps around to the first token
on the ring.

## Virtual Nodes

A physical node is represented by many virtual nodes.

Virtual nodes improve key distribution and reduce the probability that one
physical node owns a disproportionately large portion of the hash space.

The default ring uses 128 virtual nodes per physical node.

Higher virtual-node counts can improve balance at the cost of additional ring
metadata and membership-update work.

## Determinism

Given:

- the same hash algorithm
- the same virtual-node count
- the same physical node IDs

two independently constructed rings produce the same key placement regardless
of physical-node insertion order.

This property is required for distributed routing.

## Membership Changes

Adding a node inserts only that node's virtual tokens.

Existing keys move only when the new tokens become their first clockwise
owner.

Removing a node removes its tokens and transfers affected keys to the next
clockwise owners.

Consistent hashing therefore avoids remapping the entire keyspace when cluster
membership changes.

## Rebalance Planning

The rebalance planner compares key ownership between two ring states.

For every key whose owner changes, the plan records:

- key
- previous owner
- new owner

This representation will later drive physical partition transfer when cluster
membership and replication features are introduced.

## Partition Router

PartitionRouter provides the boundary between key placement and higher-level
database operations.

It converts a key into its owning physical node without embedding network
transport into the partitioning subsystem.

Future distributed features can use this routing boundary for replication,
remote requests, failover, and cluster coordination.

## Current Scope

Feature 5 implements placement and rebalance calculation.

It does not yet implement:

- network communication between nodes
- replica placement
- automatic failure detection
- distributed membership consensus
- physical key migration
- quorum reads or writes

Those concerns belong to later distributed-system features.
