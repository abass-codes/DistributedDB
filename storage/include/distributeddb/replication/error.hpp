#pragma once

#include <stdexcept>
#include <string>

namespace distributeddb::replication {

class ReplicationError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class InvalidReplicationFactorError : public ReplicationError {
public:
    using ReplicationError::ReplicationError;
};

class InsufficientReplicasError : public ReplicationError {
public:
    using ReplicationError::ReplicationError;
};

class ConsistencyUnavailableError : public ReplicationError {
public:
    ConsistencyUnavailableError(
        std::size_t required,
        std::size_t available,
        std::string operation);

    [[nodiscard]] std::size_t required() const noexcept;
    [[nodiscard]] std::size_t available() const noexcept;
    [[nodiscard]] const std::string& operation() const noexcept;

private:
    std::size_t required_;
    std::size_t available_;
    std::string operation_;
};

}  // namespace distributeddb::replication
