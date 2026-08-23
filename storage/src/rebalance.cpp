#include "distributeddb/partitioning/rebalance.hpp"

#include <stdexcept>

namespace distributeddb::partitioning {

std::size_t RebalancePlan::movement_count() const noexcept {
    return movements.size();
}

RebalancePlan plan_rebalance(
    const ConsistentHashRing& before,
    const ConsistentHashRing& after,
    const std::vector<std::string>& keys) {

    RebalancePlan plan;

    for (const auto& key : keys) {
        const auto old_owner = before.locate(key);
        const auto new_owner = after.locate(key);

        if (!old_owner.has_value() ||
            !new_owner.has_value()) {

            throw std::invalid_argument(
                "rebalance planning requires non-empty rings");
        }

        if (old_owner->id == new_owner->id) {
            continue;
        }

        plan.movements.push_back(
            KeyMovement{
                .key = key,
                .from = *old_owner,
                .to = *new_owner,
            });
    }

    return plan;
}

}  // namespace distributeddb::partitioning
