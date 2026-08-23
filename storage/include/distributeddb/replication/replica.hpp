#pragma once

#include "distributeddb/partitioning/node.hpp"

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>

namespace distributeddb::replication {

struct VersionedValue {
    std::string value;
    std::uint64_t sequence{0};
    bool tombstone{false};

    bool operator==(const VersionedValue&) const = default;
};

class Replica {
public:
    explicit Replica(partitioning::Node node);

    [[nodiscard]] const partitioning::Node& node() const noexcept;

    void set_available(bool available) noexcept;
    [[nodiscard]] bool available() const noexcept;

    void put(
        std::string key,
        std::string value,
        std::uint64_t sequence);

    void erase(
        std::string key,
        std::uint64_t sequence);

    [[nodiscard]] std::optional<VersionedValue> get(
        std::string_view key) const;

private:
    partitioning::Node node_;
    bool available_{true};
    std::unordered_map<std::string, VersionedValue> values_;
};

}  // namespace distributeddb::replication
