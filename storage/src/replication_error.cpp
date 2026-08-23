#include "distributeddb/replication/error.hpp"

#include <string>
#include <utility>

namespace distributeddb::replication {

ConsistencyUnavailableError::ConsistencyUnavailableError(
    std::size_t required,
    std::size_t available,
    std::string operation)
    : ReplicationError(
          "consistency level unavailable for " +
          operation +
          ": required=" +
          std::to_string(required) +
          ", available=" +
          std::to_string(available)),
      required_(required),
      available_(available),
      operation_(std::move(operation)) {}

std::size_t ConsistencyUnavailableError::required() const noexcept {
    return required_;
}

std::size_t ConsistencyUnavailableError::available() const noexcept {
    return available_;
}

const std::string& ConsistencyUnavailableError::operation() const noexcept {
    return operation_;
}

}  // namespace distributeddb::replication
