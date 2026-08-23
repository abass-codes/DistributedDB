# Replication and Quorum Consistency

## Purpose

DistributedDB replicates each partition across multiple distinct nodes to
remain available when individual replicas fail and to reduce the probability
of data loss.

Feature 6 introduces replication semantics independently from the transport
layer. A later networking feature will execute these operations across real
process and network boundaries.

## Replica Placement

Replica placement builds on the consistent hash ring introduced by Feature 5.

For a key:

1. hash the key
2. locate its primary owner on the ring
3. walk clockwise around the ring
4. select distinct physical nodes
5. stop when the configured replication factor is satisfied

Virtual nodes improve distribution but never cause the same physical node to
appear twice in one replica set.

The initial default model uses a replication factor of three.

## Consistency Levels

DistributedDB supports three consistency levels.

### ONE

One available replica is sufficient.

For replication factor 3:

    required acknowledgements = 1

This maximizes availability but provides weaker coordination.

### QUORUM

A strict majority of replicas must respond.

The quorum formula is:

    floor(replication_factor / 2) + 1

For replication factor 3:

    quorum = 2

QUORUM is the primary consistency mode introduced in this feature.

### ALL

Every replica must be available and acknowledge the operation.

For replication factor 3:

    required acknowledgements = 3

This provides the strongest acknowledgement requirement but the lowest
availability during replica failures.

## Replicated Writes

A coordinator determines the replica set for a key and forwards the mutation
to available replicas.

Each mutation carries a monotonically increasing sequence number.

A write succeeds only when the number of acknowledgements satisfies the
requested consistency level.

If too few replicas are available, the operation fails with an explicit
consistency-unavailable error.

## Deletes

Deletes are replicated as versioned tombstones.

A tombstone contains a sequence number and therefore participates in conflict
resolution exactly like a normal value.

This prevents an older value from being resurrected after a delete.

## Quorum Reads

The coordinator reads from available replicas and compares their versioned
state.

The value with the highest sequence number wins.

If the newest state is a tombstone, the logical result is not found.

## Read Repair

When a read discovers stale replicas, the coordinator can repair them using
the newest observed version.

For a normal value, the newest value and sequence number are copied to stale
replicas.

For a tombstone, the tombstone and sequence number are copied instead.

Read repair is synchronous in Feature 6 so correctness is easy to test and
reason about.

A later production optimization may move repairs to background work.

## Failure Model

Feature 6 models replica availability explicitly.

Unavailable replicas do not acknowledge reads or writes.

A request succeeds when enough available replicas exist for the selected
consistency level.

With replication factor 3:

| Available replicas | ONE | QUORUM | ALL |
|---:|:---:|:---:|:---:|
| 3 | yes | yes | yes |
| 2 | yes | yes | no |
| 1 | yes | no | no |
| 0 | no | no | no |

## Current Scope

This feature establishes distributed replication semantics but intentionally
does not introduce network transport.

Replica objects currently model remote storage nodes in-process.

Future features will replace the in-process invocation boundary with RPC while
preserving the consistency and coordination contracts established here.
