#include "distributeddb/partitioning/consistent_hash_ring.hpp"

#include <stdexcept>
#include <string>
#include <utility>
#include <set>

namespace distributeddb::partitioning {

namespace {

std::string virtual_node_key(
    std::string_view node_id,
    std::size_t index) {

    return std::string(node_id) + "#" + std::to_string(index);
}

}  // namespace

ConsistentHashRing::ConsistentHashRing(
    std::size_t virtual_nodes)
    : virtual_nodes_(virtual_nodes) {

    if (virtual_nodes_ == 0) {
        throw std::invalid_argument(
            "virtual node count must be greater than zero");
    }
}

void ConsistentHashRing::add_node(Node node) {
    if (node.id.empty()) {
        throw std::invalid_argument(
            "node id cannot be empty");
    }

    if (contains(node.id)) {
        throw std::invalid_argument(
            "node already exists: " + node.id);
    }

    const Node stored = node;

    for (std::size_t index = 0;
         index < virtual_nodes_;
         ++index) {

        const auto token = stable_hash(
            virtual_node_key(stored.id, index));

        const auto [_, inserted] =
            ring_.emplace(token, stored);

        if (!inserted) {
            throw std::runtime_error(
                "consistent-hash token collision");
        }
    }

    nodes_.emplace(stored.id, stored);
}

bool ConsistentHashRing::remove_node(
    std::string_view node_id) {

    const auto node_it = nodes_.find(node_id);

    if (node_it == nodes_.end()) {
        return false;
    }

    for (auto it = ring_.begin();
         it != ring_.end();) {

        if (it->second.id == node_id) {
            it = ring_.erase(it);
        } else {
            ++it;
        }
    }

    nodes_.erase(node_it);
    return true;
}

std::optional<Node> ConsistentHashRing::locate(
    std::string_view key) const {

    return locate_hash(stable_hash(key));
}

std::vector<Node> ConsistentHashRing::owners_for(
    std::string_view key,
    std::size_t count) const {
    if (count == 0 || ring_.empty()) {
        return {};
    }

    const HashValue hash = stable_hash(key);

    auto it = ring_.lower_bound(hash);

    if (it == ring_.end()) {
        it = ring_.begin();
    }

    std::vector<Node> owners;
    owners.reserve(std::min(count, nodes_.size()));

    std::set<std::string> seen_nodes;

    const auto start = it;

    do {
        const auto& node = it->second;

        if (seen_nodes.insert(node.id).second) {
            owners.push_back(node);

            if (owners.size() == count) {
                break;
            }
        }

        ++it;

        if (it == ring_.end()) {
            it = ring_.begin();
        }
    } while (it != start);

    return owners;
}

std::optional<Node> ConsistentHashRing::locate_hash(
    HashValue hash) const {

    if (ring_.empty()) {
        return std::nullopt;
    }

    auto it = ring_.lower_bound(hash);

    if (it == ring_.end()) {
        it = ring_.begin();
    }

    return it->second;
}

bool ConsistentHashRing::contains(
    std::string_view node_id) const noexcept {

    return nodes_.find(node_id) != nodes_.end();
}

std::size_t ConsistentHashRing::node_count() const noexcept {
    return nodes_.size();
}

std::size_t ConsistentHashRing::token_count() const noexcept {
    return ring_.size();
}

std::size_t ConsistentHashRing::virtual_nodes() const noexcept {
    return virtual_nodes_;
}

std::vector<Node> ConsistentHashRing::nodes() const {
    std::vector<Node> result;
    result.reserve(nodes_.size());

    for (const auto& [_, node] : nodes_) {
        result.push_back(node);
    }

    return result;
}

std::vector<RingToken> ConsistentHashRing::tokens() const {
    std::vector<RingToken> result;
    result.reserve(ring_.size());

    for (const auto& [hash, node] : ring_) {
        result.push_back(
            RingToken{
                .hash = hash,
                .node = node,
            });
    }

    return result;
}

}  // namespace distributeddb::partitioning
