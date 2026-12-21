#include "domain/PricingPolicies.hpp"

#include <algorithm>
#include <cassert>
#include <cctype>
#include <limits>
#include <memory>
#include <stdexcept>
#include <utility>

namespace domain {

namespace {

void validatePricingInputs(std::int64_t subtotalCents, int itemCount) {
    if (subtotalCents < 0) {
        throw std::invalid_argument("Subtotal cannot be negative");
    }
    if (itemCount < 0) {
        throw std::invalid_argument("Item count cannot be negative");
    }
}

// Overflow-safe computation of floor(subtotalCents * percent / 100) for 1 <= percent <= 90.
std::int64_t computePercentOf(std::int64_t subtotalCents, int percent) {
    const std::int64_t p = static_cast<std::int64_t>(percent);
    const std::int64_t quotient = subtotalCents / 100;
    const std::int64_t remainder = subtotalCents % 100;
    return quotient * p + (remainder * p) / 100;
}

std::int64_t checkedAdd(std::int64_t lhs, std::int64_t rhs, const char* context) {
    if (rhs > 0 && lhs > (std::numeric_limits<std::int64_t>::max)() - rhs) {
        throw std::overflow_error(context);
    }
    return lhs + rhs;
}

std::int64_t checkedMultiply(std::int64_t lhs, std::int64_t rhs, const char* context) {
    if (lhs == 0 || rhs == 0) {
        return 0;
    }
    if (lhs > (std::numeric_limits<std::int64_t>::max)() / rhs) {
        throw std::overflow_error(context);
    }
    return lhs * rhs;
}

std::string trimWhitespace(const std::string& raw) {
    std::size_t start = 0;
    while (start < raw.size() && std::isspace(static_cast<unsigned char>(raw[start])) != 0) {
        ++start;
    }
    std::size_t end = raw.size();
    while (end > start && std::isspace(static_cast<unsigned char>(raw[end - 1])) != 0) {
        --end;
    }
    return raw.substr(start, end - start);
}

std::int64_t parseStrictInt64Field(const std::string& raw, const std::string& fieldName) {
    const std::string trimmed = trimWhitespace(raw);
    if (trimmed.empty()) {
        throw std::invalid_argument("Missing integer field: " + fieldName);
    }
    std::size_t processed = 0;
    long long parsed = 0;
    try {
        parsed = std::stoll(trimmed, &processed);
    } catch (const std::exception&) {
        throw std::invalid_argument("Invalid integer value for " + fieldName + ": " + raw);
    }
    if (processed != trimmed.size()) {
        throw std::invalid_argument("Trailing characters in integer field " + fieldName + ": " +
                                    raw);
    }
    return static_cast<std::int64_t>(parsed);
}

int parseStrictIntField(const std::string& raw, const std::string& fieldName) {
    const std::int64_t value = parseStrictInt64Field(raw, fieldName);
    if (value < (std::numeric_limits<int>::min)() || value > (std::numeric_limits<int>::max)()) {
        throw std::invalid_argument("Integer overflow for " + fieldName + ": " + raw);
    }
    return static_cast<int>(value);
}

}  // namespace

// --- CappedPercentagePromotionPolicy ---

CappedPercentagePromotionPolicy::CappedPercentagePromotionPolicy(std::string policyId,
                                                                 int discountPercent,
                                                                 std::int64_t maxDiscountCents)
    : policyId_(std::move(policyId)),
      discountPercent_(discountPercent),
      maxDiscountCents_(maxDiscountCents) {
    if (policyId_.empty()) {
        throw std::invalid_argument("Policy ID cannot be empty");
    }
    if (discountPercent_ < 1 || discountPercent_ > 90) {
        throw std::invalid_argument("Capped percentage discount must be between 1 and 90");
    }
    if (maxDiscountCents_ <= 0) {
        throw std::invalid_argument("Maximum discount cap must be positive");
    }
    assert(keepsPromise());
}

bool CappedPercentagePromotionPolicy::keepsPromise() const {
    return !policyId_.empty() && discountPercent_ >= 1 && discountPercent_ <= 90 &&
           maxDiscountCents_ > 0;
}

std::string CappedPercentagePromotionPolicy::describe() const {
    return "CappedPercentagePromo(" + policyId_ + ": " + std::to_string(discountPercent_) +
           "% cap=" + std::to_string(maxDiscountCents_) + ")";
}

std::int64_t CappedPercentagePromotionPolicy::calculateDiscountCents(std::int64_t subtotalCents,
                                                                     int itemCount) const {
    validatePricingInputs(subtotalCents, itemCount);
    const std::int64_t rawDiscount = computePercentOf(subtotalCents, discountPercent_);
    return std::min(subtotalCents, std::min(rawDiscount, maxDiscountCents_));
}

// --- VipTierPromotionPolicy ---

VipTierPromotionPolicy::VipTierPromotionPolicy(std::string policyId,
                                               std::int64_t minSubtotalCents,
                                               int discountPercent)
    : policyId_(std::move(policyId)),
      minSubtotalCents_(minSubtotalCents),
      discountPercent_(discountPercent) {
    if (policyId_.empty()) {
        throw std::invalid_argument("Policy ID cannot be empty");
    }
    if (minSubtotalCents_ <= 0) {
        throw std::invalid_argument("VIP minimum subtotal must be positive");
    }
    if (discountPercent_ < 1 || discountPercent_ > 90) {
        throw std::invalid_argument("VIP discount percent must be between 1 and 90");
    }
    assert(keepsPromise());
}

bool VipTierPromotionPolicy::keepsPromise() const {
    return !policyId_.empty() && minSubtotalCents_ > 0 && discountPercent_ >= 1 &&
           discountPercent_ <= 90;
}

std::string VipTierPromotionPolicy::describe() const {
    return "VipTierPromo(" + policyId_ + ": >=" + std::to_string(minSubtotalCents_) + " -> " +
           std::to_string(discountPercent_) + "%)";
}

std::int64_t VipTierPromotionPolicy::calculateDiscountCents(std::int64_t subtotalCents,
                                                            int itemCount) const {
    validatePricingInputs(subtotalCents, itemCount);
    if (subtotalCents < minSubtotalCents_) {
        return 0;
    }
    return std::min(subtotalCents, computePercentOf(subtotalCents, discountPercent_));
}

// --- ExpressShippingPolicy ---

ExpressShippingPolicy::ExpressShippingPolicy(std::string policyId,
                                             std::int64_t baseFeeCents,
                                             std::int64_t perItemFeeCents)
    : policyId_(std::move(policyId)),
      baseFeeCents_(baseFeeCents),
      perItemFeeCents_(perItemFeeCents) {
    if (policyId_.empty()) {
        throw std::invalid_argument("Policy ID cannot be empty");
    }
    if (baseFeeCents_ < 0) {
        throw std::invalid_argument("Express base fee cannot be negative");
    }
    if (perItemFeeCents_ < 0) {
        throw std::invalid_argument("Express per-item fee cannot be negative");
    }
    assert(keepsPromise());
}

bool ExpressShippingPolicy::keepsPromise() const {
    return !policyId_.empty() && baseFeeCents_ >= 0 && perItemFeeCents_ >= 0;
}

std::string ExpressShippingPolicy::describe() const {
    return "ExpressShipping(" + policyId_ + ": base=" + std::to_string(baseFeeCents_) +
           ", perItem=" + std::to_string(perItemFeeCents_) + ")";
}

std::int64_t ExpressShippingPolicy::calculateShippingFeeCents(std::int64_t subtotalCents,
                                                              int itemCount) const {
    validatePricingInputs(subtotalCents, itemCount);
    const std::int64_t surcharge =
        checkedMultiply(perItemFeeCents_, static_cast<std::int64_t>(itemCount),
                        "Express shipping surcharge overflows int64");
    return checkedAdd(baseFeeCents_, surcharge, "Express shipping total fee overflows int64");
}

// --- TieredItemShippingPolicy ---

TieredItemShippingPolicy::TieredItemShippingPolicy(std::string policyId,
                                                   std::int64_t baseFeeCents,
                                                   int freeItemThreshold,
                                                   std::int64_t extraPerItemFeeCents)
    : policyId_(std::move(policyId)),
      baseFeeCents_(baseFeeCents),
      freeItemThreshold_(freeItemThreshold),
      extraPerItemFeeCents_(extraPerItemFeeCents) {
    if (policyId_.empty()) {
        throw std::invalid_argument("Policy ID cannot be empty");
    }
    if (baseFeeCents_ < 0) {
        throw std::invalid_argument("Tiered shipping base fee cannot be negative");
    }
    if (freeItemThreshold_ < 1) {
        throw std::invalid_argument("Free item threshold must be >= 1");
    }
    if (extraPerItemFeeCents_ < 0) {
        throw std::invalid_argument("Extra per-item fee cannot be negative");
    }
    assert(keepsPromise());
}

bool TieredItemShippingPolicy::keepsPromise() const {
    return !policyId_.empty() && baseFeeCents_ >= 0 && freeItemThreshold_ >= 1 &&
           extraPerItemFeeCents_ >= 0;
}

std::string TieredItemShippingPolicy::describe() const {
    return "TieredItemShipping(" + policyId_ + ": base=" + std::to_string(baseFeeCents_) +
           ", included<=" + std::to_string(freeItemThreshold_) +
           ", extra=" + std::to_string(extraPerItemFeeCents_) + ")";
}

std::int64_t TieredItemShippingPolicy::calculateShippingFeeCents(std::int64_t subtotalCents,
                                                                 int itemCount) const {
    validatePricingInputs(subtotalCents, itemCount);
    if (itemCount <= freeItemThreshold_) {
        return baseFeeCents_;
    }
    const std::int64_t extraItems = static_cast<std::int64_t>(itemCount - freeItemThreshold_);
    const std::int64_t surcharge =
        checkedMultiply(extraItems, extraPerItemFeeCents_,
                        "Tiered shipping surcharge overflows int64");
    return checkedAdd(baseFeeCents_, surcharge, "Tiered shipping total fee overflows int64");
}

// --- PolicyFactory OCP Extension ---

void registerExtendedPolicies(PolicyFactory& factory) {
    factory.registerPolicyType("capped_percentage_promo", [](const ports::PolicyConfigRecord& cfg) {
        const int percent = parseStrictIntField(cfg.paramValue, "discountPercent");
        const std::int64_t cap = parseStrictInt64Field(cfg.extraValue, "maxDiscountCents");
        return std::make_unique<CappedPercentagePromotionPolicy>(cfg.policyId, percent, cap);
    });

    factory.registerPolicyType("vip_tier_promo", [](const ports::PolicyConfigRecord& cfg) {
        const std::int64_t minSubtotal = parseStrictInt64Field(cfg.paramValue, "minSubtotalCents");
        const int percent = parseStrictIntField(cfg.extraValue, "discountPercent");
        return std::make_unique<VipTierPromotionPolicy>(cfg.policyId, minSubtotal, percent);
    });

    factory.registerPolicyType("express_shipping", [](const ports::PolicyConfigRecord& cfg) {
        const std::int64_t baseFee = parseStrictInt64Field(cfg.paramValue, "baseFeeCents");
        const std::int64_t perItemFee = parseStrictInt64Field(cfg.extraValue, "perItemFeeCents");
        return std::make_unique<ExpressShippingPolicy>(cfg.policyId, baseFee, perItemFee);
    });

    factory.registerPolicyType("tiered_item_shipping", [](const ports::PolicyConfigRecord& cfg) {
        const std::int64_t baseFee = parseStrictInt64Field(cfg.paramValue, "baseFeeCents");
        const std::size_t sep = cfg.extraValue.find(':');
        if (sep == std::string::npos || cfg.extraValue.find(':', sep + 1) != std::string::npos) {
            throw std::invalid_argument(
                "tiered_item_shipping extra_value must be 'threshold:extraFeeCents'");
        }
        const int threshold =
            parseStrictIntField(cfg.extraValue.substr(0, sep), "freeItemThreshold");
        const std::int64_t extraFee =
            parseStrictInt64Field(cfg.extraValue.substr(sep + 1), "extraPerItemFeeCents");
        return std::make_unique<TieredItemShippingPolicy>(cfg.policyId, baseFee, threshold,
                                                          extraFee);
    });
}

}  // namespace domain
