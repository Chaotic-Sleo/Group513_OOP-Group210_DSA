#ifndef DOMAIN_PORTS_ISHIPPING_FEE_POLICY_HPP
#define DOMAIN_PORTS_ISHIPPING_FEE_POLICY_HPP

#include <cstdint>

#include "domain/ports/IPricingPolicy.hpp"

namespace domain::ports {

// Invariant: Specialized shipping-fee contract extending IPricingPolicy (MC3).
// category() is locked to PolicyCategory::Shipping (final), guaranteeing LSP
// compatibility with Order::recalculateTotals() and PolicyFactory registries.
// calculateShippingFeeCents() must reject negative inputs and return a fee >= 0.
class IShippingFeePolicy : public IPricingPolicy {
public:
    ~IShippingFeePolicy() override = default;

    PolicyCategory category() const final { return PolicyCategory::Shipping; }

    virtual std::int64_t calculateShippingFeeCents(std::int64_t subtotalCents,
                                                   int itemCount) const = 0;

    std::int64_t calculateAmountCents(std::int64_t subtotalCents, int itemCount) const final {
        return calculateShippingFeeCents(subtotalCents, itemCount);
    }
};

}  // namespace domain::ports

#endif  // DOMAIN_PORTS_ISHIPPING_FEE_POLICY_HPP
