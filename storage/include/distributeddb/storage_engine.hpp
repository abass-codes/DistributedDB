#pragma once

#include "distributeddb/storage/types.hpp"
#include "distributeddb/storage/wal.hpp"

#include <filesystem>
#include <optional>
#include <string>
#include <unordered_map>

namespace distributeddb {

class StorageEngine {
public:
    explicit StorageEngine(std::filesystem::path data_directory);

    void open();
    void close();

    void put(const std::string& key, const std::string& value);
    [[nodiscard]] std::optional<std::string> get(const std::string& key) const;
    bool erase(const std::string& key);

    [[nodiscard]] bool initialized() const noexcept;
    [[nodiscard]] const std::filesystem::path& data_directory() const noexcept;
    [[nodiscard]] storage::SequenceNumber sequence() const noexcept;
    [[nodiscard]] std::size_t size() const noexcept;

private:
    void recover();

    std::filesystem::path data_directory_;
    storage::WriteAheadLog wal_;
    std::unordered_map<std::string, std::string> entries_;
    storage::SequenceNumber sequence_{0};
    bool initialized_{false};
};

}  // namespace distributeddb
