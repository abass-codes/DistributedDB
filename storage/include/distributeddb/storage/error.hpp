#pragma once

#include <stdexcept>
#include <string>

namespace distributeddb::storage {

class StorageError : public std::runtime_error {
public:
    explicit StorageError(const std::string& message)
        : std::runtime_error(message) {}
};

class WalError : public StorageError {
public:
    explicit WalError(const std::string& message)
        : StorageError(message) {}
};

class WalCorruptionError : public WalError {
public:
    explicit WalCorruptionError(const std::string& message)
        : WalError(message) {}
};

}  // namespace distributeddb::storage
