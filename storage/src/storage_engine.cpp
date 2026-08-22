#include "distributeddb/storage_engine.hpp"

#include <utility>

namespace distributeddb {

StorageEngine::StorageEngine(std::string data_directory)
    : data_directory_(std::move(data_directory)),
      initialized_(!data_directory_.empty()) {}

const std::string& StorageEngine::data_directory() const noexcept {
    return data_directory_;
}

bool StorageEngine::initialized() const noexcept {
    return initialized_;
}

} // namespace distributeddb
