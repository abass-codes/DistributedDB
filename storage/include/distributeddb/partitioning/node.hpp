#pragma once

#include <compare>
#include <string>

namespace distributeddb::partitioning {

struct Node {
    std::string id;

    auto operator<=>(const Node&) const = default;
};

}  // namespace distributeddb::partitioning
