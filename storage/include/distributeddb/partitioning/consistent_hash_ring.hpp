#pragma once

#include "distributeddb/partitioning/hash.hpp"
#include "distributeddb/partitioning/node.hpp"

#include <cstddef>
#include <map>
#include <optional>
#include <string_view>
#include <vector>

namespace distributeddb::partitioning {

struct RingToken {
    HashValue hash{0};
    Node node;

    auto operator<=>(const RingToken&) const = default;
};

class ConsistentHashRing {
public:
    explicit ConsistentHashRing(std::size_t virtual_nodes = 128);

    void add_node(Node node);
    bool remove_node(std::string_view node_id);

    [[nodiscard]] std::optional<Node> locate(
        std::string_view key) const;

    [[nodiscard]] std::vector<Node> owners_for(
        std::string_view key,
        std::size_t count) const;

    [[nodiscard]] std::optional<Node> locate_hash(
        HashValue hash) const;

    [[nodiscard]] bool contains(
        std::string_view node_id) const noexcept;

    [[nodiscard]] std::size_t node_count() const noexcept;
    [[nodiscard]] std::size_t token_count() const noexcept;
    [[nodiscard]] std::size_t virtual_nodes() const noexcept;

    [[nodiscard]] std::vector<Node> nodes() const;
    [[nodiscard]] std::vector<RingToken> tokens() const;

private:
    std::size_t virtual_nodes_;
    std::map<HashValue, Node> ring_;
    std::map<std::string, Node, std::less<>> nodes_;
};

}  // namespace distributeddb::partitioning
