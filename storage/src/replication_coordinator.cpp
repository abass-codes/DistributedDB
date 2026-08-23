#include "distributeddb/replication/coordinator.hpp"

#include "distributeddb/replication/error.hpp"

#include <algorithm>
#include <utility>
#include <vector>

namespace distributeddb::replication {

ReplicationCoordinator::ReplicationCoordinator(
    std::vector<std::shared_ptr<Replica>> replicas)
    : replicas_(std::move(replicas)) {
    if (replicas_.empty()) {
        throw InvalidReplicationFactorError(
            "replication coordinator requires at least one replica");
    }
}

std::size_t ReplicationCoordinator::required(
    ConsistencyLevel consistency) const {
    return required_acknowledgements(
        consistency,
        replicas_.size());
}

WriteResult ReplicationCoordinator::put(
    const std::string& key,
    const std::string& value,
    std::uint64_t sequence,
    ConsistencyLevel consistency) {
    const auto required_count = required(consistency);

    std::size_t available = 0;

    for (const auto& replica : replicas_) {
        if (replica->available()) {
            ++available;
        }
    }

    if (available < required_count) {
        throw ConsistencyUnavailableError(
            required_count,
            available,
            "write");
    }

    std::size_t acknowledgements = 0;

    for (const auto& replica : replicas_) {
        if (!replica->available()) {
            continue;
        }

        replica->put(key, value, sequence);
        ++acknowledgements;
    }

    return WriteResult{
        .required = required_count,
        .acknowledged = acknowledgements,
        .sequence = sequence,
    };
}

WriteResult ReplicationCoordinator::erase(
    const std::string& key,
    std::uint64_t sequence,
    ConsistencyLevel consistency) {
    const auto required_count = required(consistency);

    std::size_t available = 0;

    for (const auto& replica : replicas_) {
        if (replica->available()) {
            ++available;
        }
    }

    if (available < required_count) {
        throw ConsistencyUnavailableError(
            required_count,
            available,
            "delete");
    }

    std::size_t acknowledgements = 0;

    for (const auto& replica : replicas_) {
        if (!replica->available()) {
            continue;
        }

        replica->erase(key, sequence);
        ++acknowledgements;
    }

    return WriteResult{
        .required = required_count,
        .acknowledged = acknowledgements,
        .sequence = sequence,
    };
}

ReadResult ReplicationCoordinator::get(
    std::string_view key,
    ConsistencyLevel consistency,
    bool repair) {
    const auto required_count = required(consistency);

    struct Response {
        std::shared_ptr<Replica> replica;
        std::optional<VersionedValue> value;
    };

    std::vector<Response> responses;

    for (const auto& replica : replicas_) {
        if (!replica->available()) {
            continue;
        }

        responses.push_back(
            Response{
                .replica = replica,
                .value = replica->get(key),
            });
    }

    if (responses.size() < required_count) {
        throw ConsistencyUnavailableError(
            required_count,
            responses.size(),
            "read");
    }

    std::optional<VersionedValue> newest;

    for (const auto& response : responses) {
        if (!response.value.has_value()) {
            continue;
        }

        if (
            !newest.has_value() ||
            response.value->sequence > newest->sequence) {
            newest = response.value;
        }
    }

    std::size_t repairs = 0;

    if (repair && newest.has_value()) {
        for (const auto& response : responses) {
            const bool stale =
                !response.value.has_value() ||
                response.value->sequence < newest->sequence ||
                response.value->tombstone != newest->tombstone ||
                response.value->value != newest->value;

            if (!stale) {
                continue;
            }

            if (newest->tombstone) {
                response.replica->erase(
                    std::string(key),
                    newest->sequence);
            } else {
                response.replica->put(
                    std::string(key),
                    newest->value,
                    newest->sequence);
            }

            ++repairs;
        }
    }

    if (!newest.has_value() || newest->tombstone) {
        return ReadResult{
            .value = std::nullopt,
            .required = required_count,
            .responses = responses.size(),
            .sequence =
                newest.has_value()
                    ? newest->sequence
                    : 0,
            .repairs = repairs,
        };
    }

    return ReadResult{
        .value = newest->value,
        .required = required_count,
        .responses = responses.size(),
        .sequence = newest->sequence,
        .repairs = repairs,
    };
}

std::size_t ReplicationCoordinator::replication_factor() const noexcept {
    return replicas_.size();
}

}  // namespace distributeddb::replication
