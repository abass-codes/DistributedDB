#include "distributeddb/storage_engine.hpp"

#include <cassert>
#include <iostream>

int main() {
    distributeddb::StorageEngine engine("./data/test");

    assert(engine.initialized());
    assert(engine.data_directory() == "./data/test");

    std::cout << "storage_engine_test: PASS\n";
    return 0;
}
