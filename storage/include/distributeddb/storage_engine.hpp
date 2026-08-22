#pragma once

#include <string>

namespace distributeddb {

class StorageEngine {
public:
    explicit StorageEngine(std::string data_directory);

    const std::string& data_directory() const noexcept;
    bool initialized() const noexcept;

private:
    std::string data_directory_;
    bool initialized_;
};

} // namespace distributeddb
