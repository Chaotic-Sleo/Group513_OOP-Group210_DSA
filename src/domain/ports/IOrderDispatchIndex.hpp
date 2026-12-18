#ifndef DOMAIN_PORTS_IORDER_DISPATCH_INDEX_HPP
#define DOMAIN_PORTS_IORDER_DISPATCH_INDEX_HPP

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <utility>

namespace domain::ports {

// Invariant: !orderId.empty() && priorityScore >= 0 && createdAtEpoch >= 0.
struct DispatchTicket {
    std::string orderId;
    int priorityScore = 0;
    std::int64_t createdAtEpoch = 0;

    DispatchTicket() = default;
    DispatchTicket(std::string id, int priority, std::int64_t createdEpoch)
        : orderId(std::move(id)), priorityScore(priority), createdAtEpoch(createdEpoch) {
        if (orderId.empty()) {
            throw std::invalid_argument("DispatchTicket orderId cannot be empty");
        }
        if (priorityScore < 0) {
            throw std::invalid_argument("DispatchTicket priorityScore cannot be negative");
        }
        if (createdAtEpoch < 0) {
            throw std::invalid_argument("DispatchTicket createdAtEpoch cannot be negative");
        }
        assert(keepsPromise());
    }

    bool keepsPromise() const {
        return !orderId.empty() && priorityScore >= 0 && createdAtEpoch >= 0;
    }
};

// Strict weak ordering: returns true iff lhs has STRICTLY HIGHER dispatch priority than rhs.
// Higher priorityScore wins; tie-breaker favors earlier createdAtEpoch, then smaller orderId.
inline bool hasHigherDispatchPriority(const DispatchTicket& lhs, const DispatchTicket& rhs) {
    if (lhs.priorityScore != rhs.priorityScore) {
        return lhs.priorityScore > rhs.priorityScore;
    }
    if (lhs.createdAtEpoch != rhs.createdAtEpoch) {
        return lhs.createdAtEpoch < rhs.createdAtEpoch;
    }
    return lhs.orderId < rhs.orderId;
}

// Invariant: Pure abstract dispatch priority index port (MC2a).
// Decouples Domain Core from the IndexedHeap DSA implementation.
class IOrderDispatchIndex {
public:
    virtual ~IOrderDispatchIndex() = default;

    virtual void enqueue(const DispatchTicket& ticket) = 0;
    virtual bool contains(const std::string& orderId) const = 0;
    virtual void updatePriority(const std::string& orderId, int newPriorityScore) = 0;
    virtual void remove(const std::string& orderId) = 0;

    virtual const DispatchTicket& peekTop() const = 0;
    virtual DispatchTicket popTop() = 0;

    virtual std::size_t size() const = 0;
    virtual bool empty() const = 0;
};

}  // namespace domain::ports

#endif  // DOMAIN_PORTS_IORDER_DISPATCH_INDEX_HPP
