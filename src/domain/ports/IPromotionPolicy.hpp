#ifndef DOMAIN_PORTS_IPROMOTION_POLICY_HPP
#define DOMAIN_PORTS_IPROMOTION_POLICY_HPP

#include <cstdint>

#include "domain/ports/IPricingPolicy.hpp"

namespace domain::ports {

// Invariant: Specialized promotion contract extending IPricingPolicy (MC3).
// category() is locked to PolicyCategory::Promotion (final), guaranteeing LSP
// compatibility with Order::recalculateTotals() and PolicyFactory registries.
// calculateDiscountCents() must reject negative inputs and return a value in [0, subtotalCents].
class IPromotionPolicy : public IPricingPolicy {
public:
    ~IPromotionPolicy() override = default;

    PolicyCategory category() const final { return PolicyCategory::Promotion; }

    virtual std::int64_t calculateDiscountCents(std::int64_t subtotalCents,
                                                int itemCount) const = 0;

    std::int64_t calculateAmountCents(std::int64_t subtotalCents, int itemCount) const final {
        return calculateDiscountCents(subtotalCents, itemCount);
    }
};

}  // namespace domain::ports

#endif  // DOMAIN_PORTS_IPROMOTION_POLICY_HPP
