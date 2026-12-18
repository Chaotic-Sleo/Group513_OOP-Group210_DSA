#ifndef DSA_ADAPTERS_ORDER_DISPATCH_HEAP_ADAPTER_HPP
#define DSA_ADAPTERS_ORDER_DISPATCH_HEAP_ADAPTER_HPP

#include <cstddef>
#include <stdexcept>
#include <string>

#include "domain/ports/IOrderDispatchIndex.hpp"
#include "dsa/IndexedHeap.hpp"

namespace dsa::adapters {

struct DispatchTicketHigher {
    bool operator()(const domain::ports::DispatchTicket& lhs,
                    const domain::ports::DispatchTicket& rhs) const {
        return domain::ports::hasHigherDispatchPriority(lhs, rhs);
    }
};

// Adapter isolating template dsa::IndexedHeap from Domain Core behind IOrderDispatchIndex.
class OrderDispatchHeapAdapter : public domain::ports::IOrderDispatchIndex {
public:
    explicit OrderDispatchHeapAdapter(std::size_t initialCapacity = 32)
        : heap_(initialCapacity) {}

    void enqueue(const domain::ports::DispatchTicket& ticket) override {
        if (!ticket.keepsPromise()) {
            throw std::invalid_argument("OrderDispatchHeapAdapter::enqueue: invalid ticket");
        }
        heap_.push(ticket.orderId, ticket);
    }

    bool contains(const std::string& orderId) const override {
        return heap_.contains(orderId);
    }

    void updatePriority(const std::string& orderId, int newPriorityScore) override {
        if (newPriorityScore < 0) {
            throw std::invalid_argument("OrderDispatchHeapAdapter::updatePriority: priority cannot be negative");
        }
        domain::ports::DispatchTicket updated = heap_.get(orderId);
        updated.priorityScore = newPriorityScore;
        heap_.update(orderId, updated);
    }

    void remove(const std::string& orderId) override {
        heap_.remove(orderId);
    }

    const domain::ports::DispatchTicket& peekTop() const override {
        return heap_.peekTop().value;
    }

    domain::ports::DispatchTicket popTop() override {
        return heap_.popTopEntry().value;
    }

    std::size_t size() const override {
        return heap_.size();
    }

    bool empty() const override {
        return heap_.empty();
    }

    const IndexedHeap<std::string, domain::ports::DispatchTicket, DispatchTicketHigher>& underlying() const {
        return heap_;
    }

private:
    IndexedHeap<std::string, domain::ports::DispatchTicket, DispatchTicketHigher> heap_;
};

}  // namespace dsa::adapters

#endif  // DSA_ADAPTERS_ORDER_DISPATCH_HEAP_ADAPTER_HPP
