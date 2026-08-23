# Storage Engine

## Feature 2 Architecture

The Feature 2 storage path is:

    client mutation
          |
          v
    StorageEngine
          |
          v
    WAL append
          |
          v
    WAL fsync
          |
          v
    in-memory state

Reads are currently served from the in-memory key/value state.

At startup:

    active.wal
        |
        v
    validate records
        |
        v
    replay mutations
        |
        v
    rebuild in-memory state

## Write Path

PUT:

1. validate the key
2. allocate the next sequence number
3. encode a PUT WAL record
4. append the record
5. synchronize the WAL
6. update in-memory state
7. publish the new sequence number

DELETE follows the same durability ordering.

## Read Path

GET currently performs a lookup against the mutable in-memory state.

This is intentionally temporary.

Feature 3 introduces MemTables and SSTables, which replace this simple
in-memory representation with the first real LSM storage layers.

## Failure Model

Feature 2 addresses:

- process restart
- WAL replay
- incomplete final writes
- record corruption
- invalid WAL metadata
- non-monotonic sequence numbers

Distributed replication failures are outside this feature and are handled by
later distributed-system features.
