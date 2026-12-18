#ifndef DOMAIN_POLICY_FACTORY_HPP
#define DOMAIN_POLICY_FACTORY_HPP

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "domain/ports/IPersistence.hpp"
#include "domain/ports/IPricingPolicy.hpp"

namespace domain {

// Invariant: !policyId_.empty() && discountPercent_ >= 1 && discountPercent_ <= 90.
class PercentageDiscountPolicy final : public ports::IPricingPolicy {
public:
    PercentageDiscountPolicy(std::string policyId, int discountPercent);

    bool keepsPromise() const;
    const std::string& policyId() const override { return policyId_; }
    ports::PolicyCategory category() const override { return ports::PolicyCategory::Promotion; }
    std::string describe() const override;
    std::int64_t calculateAmountCents(std::int64_t subtotalCents, int itemCount) const override;

    int discountPercent() const { return discountPercent_; }

private:
    std::string policyId_;
    int discountPercent_;
};

// Invariant: !policyId_.empty() && discountCents_ > 0 && minSubtotalCents_ >= 0.
class FixedAmountDiscountPolicy final : public ports::IPricingPolicy {
public:
    FixedAmountDiscountPolicy(std::string policyId,
                              std::int64_t discountCents,
                              std::int64_t minSubtotalCents = 0);

    bool keepsPromise() const;
    const std::string& policyId() const override { return policyId_; }
    ports::PolicyCategory category() const override { return ports::PolicyCategory::Promotion; }
    std::string describe() const override;
    std::int64_t calculateAmountCents(std::int64_t subtotalCents, int itemCount) const override;

    std::int64_t discountCents() const { return discountCents_; }
    std::int64_t minSubtotalCents() const { return minSubtotalCents_; }

private:
    std::string policyId_;
    std::int64_t discountCents_;
    std::int64_t minSubtotalCents_;
};

// Invariant: !policyId_.empty() && minItemCount_ >= 2 && discountPercent_ >= 1 && discountPercent_ <= 90.
class BulkTierDiscountPolicy final : public ports::IPricingPolicy {
public:
    BulkTierDiscountPolicy(std::string policyId, int minItemCount, int discountPercent);

    bool keepsPromise() const;
    const std::string& policyId() const override { return policyId_; }
    ports::PolicyCategory category() const override { return ports::PolicyCategory::Promotion; }
    std::string describe() const override;
    std::int64_t calculateAmountCents(std::int64_t subtotalCents, int itemCount) const override;

    int minItemCount() const { return minItemCount_; }
    int discountPercent() const { return discountPercent_; }

private:
    std::string policyId_;
    int minItemCount_;
    int discountPercent_;
};

// Invariant: !policyId_.empty() && feeCents_ >= 0.
class FlatShippingPolicy final : public ports::IPricingPolicy {
public:
    FlatShippingPolicy(std::string policyId, std::int64_t feeCents);

    bool keepsPromise() const;
    const std::string& policyId() const override { return policyId_; }
    ports::PolicyCategory category() const override { return ports::PolicyCategory::Shipping; }
    std::string describe() const override;
    std::int64_t calculateAmountCents(std::int64_t subtotalCents, int itemCount) const override;

    std::int64_t feeCents() const { return feeCents_; }

private:
    std::string policyId_;
    std::int64_t feeCents_;
};

// Invariant: !policyId_.empty() && baseFeeCents_ >= 0 && freeThresholdCents_ > 0.
class FreeShippingThresholdPolicy final : public ports::IPricingPolicy {
public:
    FreeShippingThresholdPolicy(std::string policyId,
                                std::int64_t baseFeeCents,
                                std::int64_t freeThresholdCents);

    bool keepsPromise() const;
    const std::string& policyId() const override { return policyId_; }
    ports::PolicyCategory category() const override { return ports::PolicyCategory::Shipping; }
    std::string describe() const override;
    std::int64_t calculateAmountCents(std::int64_t subtotalCents, int itemCount) const override;

    std::int64_t baseFeeCents() const { return baseFeeCents_; }
    std::int64_t freeThresholdCents() const { return freeThresholdCents_; }

private:
    std::string policyId_;
    std::int64_t baseFeeCents_;
    std::int64_t freeThresholdCents_;
};

// Invariant: creators_ contains only non-empty lowercase type keys mapped to non-empty CreatorFn.
// Instantiates concrete IPricingPolicy objects from config records without exposing concrete types
// to Order/Checkout callers and without switch/if-else chains on type tags (OCP registry).
class PolicyFactory {
public:
    using CreatorFn =
        std::function<std::unique_ptr<ports::IPricingPolicy>(const ports::PolicyConfigRecord&)>;

    PolicyFactory();

    bool keepsPromise() const;

    void registerPolicyType(const std::string& typeKey, CreatorFn creator);
    bool supportsType(const std::string& typeKey) const;
    std::size_t registeredTypeCount() const { return creators_.size(); }

    std::unique_ptr<ports::IPricingPolicy> create(const ports::PolicyConfigRecord& config) const;
    std::unique_ptr<ports::IPricingPolicy> createFromLine(const std::string& configLine) const;
    std::vector<std::unique_ptr<ports::IPricingPolicy>> createAll(
        const std::vector<ports::PolicyConfigRecord>& configs) const;

    static ports::PolicyConfigRecord parseConfigLine(const std::string& configLine);

private:
    std::unordered_map<std::string, CreatorFn> creators_;

    static std::string normalizeKey(const std::string& raw);
    static std::int64_t parseStrictInt64(const std::string& raw, const std::string& fieldName);
    static int parseStrictInt(const std::string& raw, const std::string& fieldName);
};

}  // namespace domain

#endif  // DOMAIN_POLICY_FACTORY_HPP
