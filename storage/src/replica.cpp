#include "distributeddb/replication/replica.hpp"

#include <utility>

namespace distributeddb::replication {

Replica::Replica(partitioning::Node node)
    : node_(std::move(node)) {}

const partitioning::Node& Replica::node() const noexcept {
    return node_;
}

void Replica::set_available(bool available) noexcept {
    available_ = available;
}

bool Replica::available() const noexcept {
    return available_;
}

void Replica::put(
    std::string key,
    std::string value,
    std::uint64_t sequence) {
    auto existing = values_.find(key);

    if (
        existing != values_.end() &&
        existing->second.sequence > sequence) {
        return;
    }

    values_[std::move(key)] = VersionedValue{
        .value = std::move(value),
        .sequence = sequence,
        .tombstone = false,
    };
}

void Replica::erase(
    std::string key,
    std::uint64_t sequence) {
    auto existing = values_.find(key);

    if (
        existing != values_.end() &&
        existing->second.sequence > sequence) {
        return;
    }

    values_[std::move(key)] = VersionedValue{
        .value = {},
        .sequence = sequence,
        .tombstone = true,
    };
}

std::optional<VersionedValue> Replica::get(
    std::string_view key) const {
    const auto it = values_.find(std::string(key));

    if (it == values_.end()) {
        return std::nullopt;
    }

    return it->second;
}

}  // namespace distributeddb::replication
