#include "distributeddb/storage/memtable.hpp"

#include <utility>

namespace distributeddb::storage {

std::size_t MemTable::entry_memory_usage(
    const MemTableEntry& entry) noexcept {
    return entry.key.size() +
           entry.value.size() +
           sizeof(entry.sequence) +
           sizeof(entry.tombstone);
}

void MemTable::put(
    std::string key,
    std::string value,
    const std::uint64_t sequence) {

    auto existing = entries_.find(key);

    if (existing != entries_.end()) {
        approximate_memory_usage_ -=
            entry_memory_usage(existing->second);
    }

    MemTableEntry entry{
        std::move(key),
        std::move(value),
        sequence,
        false,
    };

    approximate_memory_usage_ += entry_memory_usage(entry);

    entries_.insert_or_assign(entry.key, std::move(entry));
}

void MemTable::erase(
    std::string key,
    const std::uint64_t sequence) {

    auto existing = entries_.find(key);

    if (existing != entries_.end()) {
        approximate_memory_usage_ -=
            entry_memory_usage(existing->second);
    }

    MemTableEntry entry{
        std::move(key),
        {},
        sequence,
        true,
    };

    approximate_memory_usage_ += entry_memory_usage(entry);

    entries_.insert_or_assign(entry.key, std::move(entry));
}

std::optional<MemTableEntry> MemTable::get(
    const std::string_view key) const {

    const auto iterator = entries_.find(key);

    if (iterator == entries_.end()) {
        return std::nullopt;
    }

    return iterator->second;
}

std::vector<MemTableEntry> MemTable::entries() const {
    std::vector<MemTableEntry> result;
    result.reserve(entries_.size());

    for (const auto& [key, entry] : entries_) {
        static_cast<void>(key);
        result.push_back(entry);
    }

    return result;
}

std::size_t MemTable::size() const noexcept {
    return entries_.size();
}

std::size_t MemTable::approximate_memory_usage() const noexcept {
    return approximate_memory_usage_;
}

bool MemTable::empty() const noexcept {
    return entries_.empty();
}

void MemTable::clear() noexcept {
    entries_.clear();
    approximate_memory_usage_ = 0;
}

}  // namespace distributeddb::storage
