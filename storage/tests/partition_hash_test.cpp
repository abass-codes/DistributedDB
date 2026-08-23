#include "distributeddb/partitioning/hash.hpp"

#include <cassert>
#include <iostream>
#include <set>
#include <string>

using distributeddb::partitioning::stable_hash;

int main() {
    assert(
        stable_hash("distributeddb") ==
        stable_hash("distributeddb"));

    assert(
        stable_hash("distributeddb") !=
        stable_hash("DistributedDB"));

    assert(stable_hash("key-a") != stable_hash("key-b"));
    assert(stable_hash("") == stable_hash(""));

    std::set<std::uint64_t> hashes;

    for (int index = 0; index < 10000; ++index) {
        hashes.insert(
            stable_hash(
                "structured-key-" +
                std::to_string(index)));
    }

    assert(hashes.size() == 10000);

    std::cout << "partition_hash_test: PASS\n";
    return 0;
}
