#include "distributeddb/replication/consistency.hpp"

#include <cassert>
#include <iostream>

using distributeddb::replication::ConsistencyLevel;
using distributeddb::replication::quorum_size;
using distributeddb::replication::required_acknowledgements;
using distributeddb::replication::to_string;

int main() {
    assert(quorum_size(1) == 1);
    assert(quorum_size(2) == 2);
    assert(quorum_size(3) == 2);
    assert(quorum_size(4) == 3);
    assert(quorum_size(5) == 3);

    assert(
        required_acknowledgements(
            ConsistencyLevel::One,
            3) == 1);

    assert(
        required_acknowledgements(
            ConsistencyLevel::Quorum,
            3) == 2);

    assert(
        required_acknowledgements(
            ConsistencyLevel::All,
            3) == 3);

    assert(to_string(ConsistencyLevel::One) == "ONE");
    assert(to_string(ConsistencyLevel::Quorum) == "QUORUM");
    assert(to_string(ConsistencyLevel::All) == "ALL");

    std::cout << "replication_consistency_test: PASS\n";
    return 0;
}
