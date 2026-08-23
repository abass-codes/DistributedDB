#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace distributeddb::storage {

struct MemTableEntry {
    std::string key;
    std::string value;
    std::uint64_t sequence{0};
    bool tombstone{false};
};

class MemTable {
public:
    void put(
        std::string key,
        std::string value,
        std::uint64_t sequence);

    void erase(
        std::string key,
        std::uint64_t sequence);

    [[nodiscard]] std::optional<MemTableEntry> get(
        std::string_view key) const;

    [[nodiscard]] std::vector<MemTableEntry> entries() const;

    [[nodiscard]] std::size_t size() const noexcept;
    [[nodiscard]] std::size_t approximate_memory_usage() const noexcept;
    [[nodiscard]] bool empty() const noexcept;

    void clear() noexcept;

private:
    std::map<std::string, MemTableEntry, std::less<>> entries_;
    std::size_t approximate_memory_usage_{0};

    static std::size_t entry_memory_usage(
        const MemTableEntry& entry) noexcept;
};

}  // namespace distributeddb::storage
