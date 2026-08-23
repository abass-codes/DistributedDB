#pragma once

#include "distributeddb/storage/types.hpp"
#include "distributeddb/storage/wal.hpp"
#include "distributeddb/storage/memtable.hpp"
#include "distributeddb/storage/compaction.hpp"
#include "distributeddb/storage/sstable.hpp"

#include <filesystem>
#include <optional>
#include <string>
#include <cstdint>
#include <string_view>
#include <vector>

namespace distributeddb {

class StorageEngine {
public:
    explicit StorageEngine(
        std::filesystem::path data_directory,
        std::size_t memtable_flush_threshold_bytes =
            4U * 1024U * 1024U);

    void open();
    void close();

    void put(const std::string& key, const std::string& value);
    [[nodiscard]] std::optional<std::string> get(const std::string& key) const;
    bool erase(const std::string& key);

    [[nodiscard]] bool initialized() const noexcept;
    [[nodiscard]] const std::filesystem::path& data_directory() const noexcept;
    [[nodiscard]] storage::SequenceNumber sequence() const noexcept;
    [[nodiscard]] std::size_t size() const noexcept;

    [[nodiscard]] storage::CompactionResult compact();
    [[nodiscard]] std::size_t sstable_count() const noexcept;

private:
    void flush_memtable();
    void maybe_compact();
    void load_sstables();
    [[nodiscard]] std::optional<storage::MemTableEntry>
    lookup_sstables(std::string_view key) const;

    void recover();

    std::filesystem::path data_directory_;
    storage::WriteAheadLog wal_;
    storage::MemTable memtable_;
    storage::Compactor compactor_;
    std::vector<storage::SSTable> sstables_;
    std::uint64_t next_generation_{1};
    std::size_t memtable_flush_threshold_bytes_;
    storage::SequenceNumber sequence_{0};
    bool initialized_{false};
};

}  // namespace distributeddb
