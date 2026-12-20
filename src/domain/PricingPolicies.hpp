#ifndef DOMAIN_PRICING_POLICIES_HPP
#define DOMAIN_PRICING_POLICIES_HPP

#include <cstdint>
#include <string>

#include "domain/PolicyFactory.hpp"
#include "domain/ports/IPromotionPolicy.hpp"
#include "domain/ports/IShippingFeePolicy.hpp"

namespace domain {

// Invariant: !policyId_.empty() && discountPercent_ >= 1 && discountPercent_ <= 90 &&
//            maxDiscountCents_ > 0.
class CappedPercentagePromotionPolicy final : public ports::IPromotionPolicy {
public:
    CappedPercentagePromotionPolicy(std::string policyId,
                                    int discountPercent,
                                    std::int64_t maxDiscountCents);

    bool keepsPromise() const;
    const std::string& policyId() const override { return policyId_; }
    std::string describe() const override;
    std::int64_t calculateDiscountCents(std::int64_t subtotalCents,
                                        int itemCount) const override;

    int discountPercent() const { return discountPercent_; }
    std::int64_t maxDiscountCents() const { return maxDiscountCents_; }

private:
    std::string policyId_;
    int discountPercent_;
    std::int64_t maxDiscountCents_;
};

// Invariant: !policyId_.empty() && minSubtotalCents_ > 0 &&
//            discountPercent_ >= 1 && discountPercent_ <= 90.
class VipTierPromotionPolicy final : public ports::IPromotionPolicy {
public:
    VipTierPromotionPolicy(std::string policyId,
                           std::int64_t minSubtotalCents,
                           int discountPercent);

    bool keepsPromise() const;
    const std::string& policyId() const override { return policyId_; }
    std::string describe() const override;
    std::int64_t calculateDiscountCents(std::int64_t subtotalCents,
                                        int itemCount) const override;

    std::int64_t minSubtotalCents() const { return minSubtotalCents_; }
    int discountPercent() const { return discountPercent_; }

private:
    std::string policyId_;
    std::int64_t minSubtotalCents_;
    int discountPercent_;
};

// Invariant: !policyId_.empty() && baseFeeCents_ >= 0 && perItemFeeCents_ >= 0.
class ExpressShippingPolicy final : public ports::IShippingFeePolicy {
public:
    ExpressShippingPolicy(std::string policyId,
                          std::int64_t baseFeeCents,
                          std::int64_t perItemFeeCents);

    bool keepsPromise() const;
    const std::string& policyId() const override { return policyId_; }
    std::string describe() const override;
    std::int64_t calculateShippingFeeCents(std::int64_t subtotalCents,
                                           int itemCount) const override;

    std::int64_t baseFeeCents() const { return baseFeeCents_; }
    std::int64_t perItemFeeCents() const { return perItemFeeCents_; }

private:
    std::string policyId_;
    std::int64_t baseFeeCents_;
    std::int64_t perItemFeeCents_;
};

// Invariant: !policyId_.empty() && baseFeeCents_ >= 0 &&
//            freeItemThreshold_ >= 1 && extraPerItemFeeCents_ >= 0.
class TieredItemShippingPolicy final : public ports::IShippingFeePolicy {
public:
    TieredItemShippingPolicy(std::string policyId,
                             std::int64_t baseFeeCents,
                             int freeItemThreshold,
                             std::int64_t extraPerItemFeeCents);

    bool keepsPromise() const;
    const std::string& policyId() const override { return policyId_; }
    std::string describe() const override;
    std::int64_t calculateShippingFeeCents(std::int64_t subtotalCents,
                                           int itemCount) const override;

    std::int64_t baseFeeCents() const { return baseFeeCents_; }
    int freeItemThreshold() const { return freeItemThreshold_; }
    std::int64_t extraPerItemFeeCents() const { return extraPerItemFeeCents_; }

private:
    std::string policyId_;
    std::int64_t baseFeeCents_;
    int freeItemThreshold_;
    std::int64_t extraPerItemFeeCents_;
};

// Registers MC3 extended policy types into an existing PolicyFactory without modifying
// Order or PolicyFactory internals (Open-Closed Principle):
//   - "capped_percentage_promo": paramValue=percent, extraValue=maxDiscountCents
//   - "vip_tier_promo"         : paramValue=minSubtotalCents, extraValue=percent
//   - "express_shipping"       : paramValue=baseFeeCents, extraValue=perItemFeeCents
//   - "tiered_item_shipping"   : paramValue=baseFeeCents, extraValue="threshold:extraFeeCents"
void registerExtendedPolicies(PolicyFactory& factory);

}  // namespace domain

#endif  // DOMAIN_PRICING_POLICIES_HPP
