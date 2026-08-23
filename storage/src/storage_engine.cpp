#include "distributeddb/storage_engine.hpp"

#include "distributeddb/storage/error.hpp"

#include <algorithm>
#include <utility>

namespace distributeddb {

StorageEngine::StorageEngine(std::filesystem::path data_directory)
    : data_directory_(std::move(data_directory)),
      wal_(data_directory_ / "wal" / "active.wal") {}

void StorageEngine::open() {
    if (initialized_) {
        return;
    }

    if (data_directory_.empty()) {
        throw storage::StorageError("data directory cannot be empty");
    }

    std::filesystem::create_directories(data_directory_);

    recover();
    wal_.open();

    initialized_ = true;
}

void StorageEngine::close() {
    if (!initialized_) {
        return;
    }

    wal_.close();
    initialized_ = false;
}

void StorageEngine::put(const std::string& key, const std::string& value) {
    if (!initialized_) {
        throw storage::StorageError("storage engine is not open");
    }

    if (key.empty()) {
        throw storage::StorageError("key cannot be empty");
    }

    const storage::SequenceNumber next_sequence = sequence_ + 1;

    storage::Record record{
        .sequence = next_sequence,
        .operation = storage::Operation::Put,
        .key = key,
        .value = value,
    };

    wal_.append(record);
    wal_.sync();

    entries_[key] = value;
    sequence_ = next_sequence;
}

std::optional<std::string> StorageEngine::get(const std::string& key) const {
    if (!initialized_) {
        throw storage::StorageError("storage engine is not open");
    }

    const auto it = entries_.find(key);

    if (it == entries_.end()) {
        return std::nullopt;
    }

    return it->second;
}

bool StorageEngine::erase(const std::string& key) {
    if (!initialized_) {
        throw storage::StorageError("storage engine is not open");
    }

    if (key.empty()) {
        throw storage::StorageError("key cannot be empty");
    }

    const auto existing = entries_.find(key);

    if (existing == entries_.end()) {
        return false;
    }

    const storage::SequenceNumber next_sequence = sequence_ + 1;

    storage::Record record{
        .sequence = next_sequence,
        .operation = storage::Operation::Delete,
        .key = key,
        .value = {},
    };

    wal_.append(record);
    wal_.sync();

    entries_.erase(existing);
    sequence_ = next_sequence;

    return true;
}

bool StorageEngine::initialized() const noexcept {
    return initialized_;
}

const std::filesystem::path& StorageEngine::data_directory() const noexcept {
    return data_directory_;
}

storage::SequenceNumber StorageEngine::sequence() const noexcept {
    return sequence_;
}

std::size_t StorageEngine::size() const noexcept {
    return entries_.size();
}

void StorageEngine::recover() {
    entries_.clear();
    sequence_ = 0;

    const auto records = wal_.replay();

    for (const auto& record : records) {
        if (record.sequence <= sequence_) {
            throw storage::WalCorruptionError(
                "WAL sequence numbers are not strictly increasing");
        }

        switch (record.operation) {
            case storage::Operation::Put:
                entries_[record.key] = record.value;
                break;

            case storage::Operation::Delete:
                entries_.erase(record.key);
                break;
        }

        sequence_ = record.sequence;
    }
}

}  // namespace distributeddb
