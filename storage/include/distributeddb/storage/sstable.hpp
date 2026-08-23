#pragma once

#include "distributeddb/storage/memtable.hpp"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace distributeddb::storage {

struct SSTableMetadata {
    std::filesystem::path path;
    std::uint64_t generation{0};
    std::uint64_t entry_count{0};
    std::uint64_t min_sequence{0};
    std::uint64_t max_sequence{0};
    std::string smallest_key;
    std::string largest_key;
};

class SSTable {
public:
    static SSTable create(
        const std::filesystem::path& directory,
        std::uint64_t generation,
        const std::vector<MemTableEntry>& entries,
        std::size_t sparse_index_interval = 16);

    static SSTable open(const std::filesystem::path& path);

    [[nodiscard]] std::optional<MemTableEntry> get(
        std::string_view key) const;

    [[nodiscard]] std::vector<MemTableEntry> entries() const;

    [[nodiscard]] const SSTableMetadata& metadata() const noexcept;

private:
    struct IndexEntry {
        std::string key;
        std::uint64_t offset{0};
    };

    SSTable(
        SSTableMetadata metadata,
        std::vector<std::uint8_t> data,
        std::vector<IndexEntry> index,
        std::uint64_t data_end);

    SSTableMetadata metadata_;
    std::vector<std::uint8_t> data_;
    std::vector<IndexEntry> index_;
    std::uint64_t data_end_{0};
};

[[nodiscard]] std::vector<std::filesystem::path> discover_sstables(
    const std::filesystem::path& directory);

}  // namespace distributeddb::storage
