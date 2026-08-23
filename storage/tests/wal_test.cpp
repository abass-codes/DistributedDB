#include "distributeddb/storage/error.hpp"
#include "distributeddb/storage/wal.hpp"

#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>

namespace {

std::filesystem::path temp_path(const std::string& name) {
    const auto path =
        std::filesystem::temp_directory_path() /
        ("distributeddb-" + name);

    std::filesystem::remove_all(path);
    std::filesystem::create_directories(path);

    return path;
}

void test_append_and_replay() {
    const auto directory = temp_path("wal-replay");
    const auto path = directory / "active.wal";

    distributeddb::storage::WriteAheadLog wal(path);
    wal.open();

    wal.append({
        .sequence = 1,
        .operation = distributeddb::storage::Operation::Put,
        .key = "alpha",
        .value = "one",
    });

    wal.append({
        .sequence = 2,
        .operation = distributeddb::storage::Operation::Delete,
        .key = "alpha",
        .value = {},
    });

    wal.sync();
    wal.close();

    const auto records = wal.replay();

    assert(records.size() == 2);
    assert(records[0].sequence == 1);
    assert(records[0].key == "alpha");
    assert(records[0].value == "one");
    assert(records[1].operation == distributeddb::storage::Operation::Delete);

    std::filesystem::remove_all(directory);
}

void test_truncated_tail_is_ignored() {
    const auto directory = temp_path("wal-truncated");
    const auto path = directory / "active.wal";

    distributeddb::storage::WriteAheadLog wal(path);
    wal.open();

    wal.append({
        .sequence = 1,
        .operation = distributeddb::storage::Operation::Put,
        .key = "safe",
        .value = "record",
    });

    wal.sync();
    wal.close();

    {
        std::ofstream output(path, std::ios::binary | std::ios::app);
        const char partial[] = {'D', 'D', 'B'};
        output.write(partial, sizeof(partial));
    }

    const auto records = wal.replay();

    assert(records.size() == 1);
    assert(records[0].key == "safe");

    std::filesystem::remove_all(directory);
}

void test_corruption_is_detected() {
    const auto directory = temp_path("wal-corruption");
    const auto path = directory / "active.wal";

    distributeddb::storage::WriteAheadLog wal(path);
    wal.open();

    wal.append({
        .sequence = 1,
        .operation = distributeddb::storage::Operation::Put,
        .key = "important",
        .value = "value",
    });

    wal.sync();
    wal.close();

    {
        std::fstream file(path, std::ios::binary | std::ios::in | std::ios::out);
        file.seekp(26);
        char byte = 0;
        file.read(&byte, 1);
        file.clear();
        file.seekp(26);
        byte ^= 0x01;
        file.write(&byte, 1);
    }

    bool detected = false;

    try {
        static_cast<void>(wal.replay());
    } catch (const distributeddb::storage::WalCorruptionError&) {
        detected = true;
    }

    assert(detected);

    std::filesystem::remove_all(directory);
}

}  // namespace

int main() {
    test_append_and_replay();
    test_truncated_tail_is_ignored();
    test_corruption_is_detected();

    std::cout << "wal_test: PASS\n";
    return 0;
}
