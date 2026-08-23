cmake_minimum_required(VERSION 3.20)

project(
    distributeddb_storage
    VERSION 0.2.0
    LANGUAGES CXX
)

option(DISTRIBUTEDDB_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

add_library(
    distributeddb_storage
    src/crc32.cpp
    src/compaction.cpp
    src/memtable.cpp
    src/sstable.cpp
    src/storage_engine.cpp
    src/wal.cpp
    src/partition_hash.cpp
    src/consistent_hash_ring.cpp
    src/rebalance.cpp
    src/replication_error.cpp
    src/replica_set.cpp
    src/replica.cpp
    src/replication_coordinator.cpp
    src/partition_router.cpp
)

target_include_directories(
    distributeddb_storage
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(
    distributeddb_storage
    PUBLIC
    cxx_std_20
)

target_compile_options(
    distributeddb_storage
    PRIVATE
    -Wall
    -Wextra
    -Wpedantic
    -Wconversion
    -Wshadow
)

if(DISTRIBUTEDDB_ENABLE_SANITIZERS)
    target_compile_options(
        distributeddb_storage
        PUBLIC
        -fsanitize=address,undefined
        -fno-omit-frame-pointer
    )

    target_link_options(
        distributeddb_storage
        PUBLIC
        -fsanitize=address,undefined
    )
endif()

enable_testing()

function(distributeddb_add_test target source)
    add_executable(${target} ${source})

    target_link_libraries(
        ${target}
        PRIVATE
        distributeddb_storage
    )

    add_test(
        NAME ${target}
        COMMAND ${target}
    )
endfunction()

distributeddb_add_test(
    crc32_test
    tests/crc32_test.cpp
)

distributeddb_add_test(
    wal_test
    tests/wal_test.cpp
)

distributeddb_add_test(
    storage_engine_test
    tests/storage_engine_test.cpp
)

distributeddb_add_test(
    partition_hash_test
    tests/partition_hash_test.cpp
)

distributeddb_add_test(
    consistent_hash_ring_test
    tests/consistent_hash_ring_test.cpp
)

distributeddb_add_test(
    rebalance_test
    tests/rebalance_test.cpp
)

distributeddb_add_test(
    partition_distribution_test
    tests/partition_distribution_test.cpp
)

distributeddb_add_test(
    partition_router_test
    tests/partition_router_test.cpp
)

distributeddb_add_test(
    partition_membership_integration_test
    tests/partition_membership_integration_test.cpp
)

distributeddb_add_test(
    memtable_test
    tests/memtable_test.cpp
)

distributeddb_add_test(
    sstable_test
    tests/sstable_test.cpp
)

distributeddb_add_test(
    memtable_sstable_integration_test
    tests/memtable_sstable_integration_test.cpp
)

distributeddb_add_test(
    compaction_test
    tests/compaction_test.cpp
)

distributeddb_add_test(
    compaction_integration_test
    tests/compaction_integration_test.cpp
)


distributeddb_add_test(
    replication_consistency_test
    tests/replication_consistency_test.cpp
)

distributeddb_add_test(
    replica_set_test
    tests/replica_set_test.cpp
)

distributeddb_add_test(
    replication_coordinator_test
    tests/replication_coordinator_test.cpp
)

distributeddb_add_test(
    quorum_failure_test
    tests/quorum_failure_test.cpp
)

distributeddb_add_test(
    read_repair_test
    tests/read_repair_test.cpp
)


distributeddb_add_test(
    replication_integration_test
    tests/replication_integration_test.cpp
)

add_executable(
    storage_benchmark
    benchmarks/storage_benchmark.cpp
)

target_link_libraries(
    storage_benchmark
    PRIVATE
    distributeddb_storage
)


add_executable(
    sstable_benchmark
    benchmarks/sstable_benchmark.cpp
)
target_link_libraries(
    sstable_benchmark
    PRIVATE distributeddb_storage
)


add_executable(
    compaction_benchmark
    benchmarks/compaction_benchmark.cpp
)

target_link_libraries(
    compaction_benchmark
    PRIVATE
    distributeddb_storage
)

add_executable(
    partitioning_benchmark
    benchmarks/partitioning_benchmark.cpp
)

target_link_libraries(
    partitioning_benchmark
    PRIVATE
    distributeddb_storage
)


add_executable(
    replication_benchmark
    benchmarks/replication_benchmark.cpp
)

target_link_libraries(
    replication_benchmark
    PRIVATE
    distributeddb_storage
)
