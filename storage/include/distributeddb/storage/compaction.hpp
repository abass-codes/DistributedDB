#pragma once

#include "distributeddb/storage/memtable.hpp"
#include "distributeddb/storage/sstable.hpp"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <vector>

namespace distributeddb::storage {

struct CompactionOptions {
    std::size_t min_tables{4};
    std::size_t max_tables{8};
};

struct CompactionResult {
    bool performed{false};
    std::size_t input_tables{0};
    std::size_t input_entries{0};
    std::size_t output_entries{0};
    std::size_t stale_entries_removed{0};
    std::uint64_t output_generation{0};
};

class Compactor {
public:
    explicit Compactor(CompactionOptions options = {});

    [[nodiscard]] bool should_compact(
        const std::vector<SSTable>& tables) const noexcept;

    [[nodiscard]] std::vector<std::size_t> select_tables(
        const std::vector<SSTable>& tables) const;

    [[nodiscard]] std::vector<MemTableEntry> merge_entries(
        const std::vector<SSTable>& tables,
        const std::vector<std::size_t>& selected) const;

    [[nodiscard]] const CompactionOptions& options() const noexcept;

private:
    CompactionOptions options_;
};

}  // namespace distributeddb::storage
