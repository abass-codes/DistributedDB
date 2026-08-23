#pragma once

#include "distributeddb/replication/consistency.hpp"
#include "distributeddb/replication/replica.hpp"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace distributeddb::replication {

struct WriteResult {
    std::size_t required{0};
    std::size_t acknowledged{0};
    std::uint64_t sequence{0};

    [[nodiscard]] bool successful() const noexcept {
        return acknowledged >= required;
    }
};

struct ReadResult {
    std::optional<std::string> value;
    std::size_t required{0};
    std::size_t responses{0};
    std::uint64_t sequence{0};
    std::size_t repairs{0};
};

class ReplicationCoordinator {
public:
    explicit ReplicationCoordinator(
        std::vector<std::shared_ptr<Replica>> replicas);

    [[nodiscard]] WriteResult put(
        const std::string& key,
        const std::string& value,
        std::uint64_t sequence,
        ConsistencyLevel consistency);

    [[nodiscard]] WriteResult erase(
        const std::string& key,
        std::uint64_t sequence,
        ConsistencyLevel consistency);

    [[nodiscard]] ReadResult get(
        std::string_view key,
        ConsistencyLevel consistency,
        bool repair = true);

    [[nodiscard]] std::size_t replication_factor() const noexcept;

private:
    [[nodiscard]] std::size_t required(
        ConsistencyLevel consistency) const;

    std::vector<std::shared_ptr<Replica>> replicas_;
};

}  // namespace distributeddb::replication
