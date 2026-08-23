#pragma once

#include <cstdint>
#include <string>

namespace distributeddb::storage {

using SequenceNumber = std::uint64_t;

enum class Operation : std::uint8_t {
    Put = 1,
    Delete = 2,
};

struct Record {
    SequenceNumber sequence;
    Operation operation;
    std::string key;
    std::string value;

    bool operator==(const Record&) const = default;
};

}  // namespace distributeddb::storage
