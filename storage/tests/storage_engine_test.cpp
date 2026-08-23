#include "distributeddb/storage_engine.hpp"

#include <cassert>
#include <filesystem>
#include <iostream>

namespace {

std::filesystem::path test_directory() {
    const auto path =
        std::filesystem::temp_directory_path() /
        "distributeddb-storage-engine-test";

    std::filesystem::remove_all(path);
    return path;
}

}  // namespace

int main() {
    const auto directory = test_directory();

    {
        distributeddb::StorageEngine engine(directory);

        engine.open();

        assert(engine.initialized());
        assert(engine.size() == 0);

        engine.put("name", "DistributedDB");
        engine.put("language", "C++");

        assert(engine.sequence() == 2);
        assert(engine.size() == 2);
        assert(engine.get("name").value() == "DistributedDB");

        assert(engine.erase("language"));
        assert(!engine.get("language").has_value());
        assert(engine.sequence() == 3);

        engine.close();
        assert(!engine.initialized());
    }

    {
        distributeddb::StorageEngine recovered(directory);

        recovered.open();

        assert(recovered.initialized());
        assert(recovered.sequence() == 3);
        assert(recovered.size() == 1);
        assert(recovered.get("name").value() == "DistributedDB");
        assert(!recovered.get("language").has_value());

        recovered.put("recovered", "yes");

        assert(recovered.sequence() == 4);
        assert(recovered.get("recovered").value() == "yes");

        recovered.close();
    }

    std::filesystem::remove_all(directory);

    std::cout << "storage_engine_test: PASS\n";
    return 0;
}
