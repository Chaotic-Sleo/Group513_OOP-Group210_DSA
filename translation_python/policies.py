"""MC3 Polymorphic pricing policies translated to Python 3.12+ using Protocol.

Mirrors C++ contracts from:
- src/domain/ports/IPromotionPolicy.hpp
- src/domain/ports/IShippingFeePolicy.hpp
- src/domain/PolicyFactory.hpp (PercentageDiscountPolicy, BulkTierDiscountPolicy)
- src/domain/PricingPolicies.hpp (CappedPercentagePromotionPolicy, ExpressShippingPolicy)
"""

from __future__ import annotations

from dataclasses import dataclass
from typing import Protocol

from translation_python.money import Money


def _validate_int_non_negative(value: int, field_name: str) -> None:
    if isinstance(value, bool) or not isinstance(value, int):
        raise TypeError(f"{field_name} must be an int (bool is not allowed)")
    if value < 0:
        raise ValueError(f"{field_name} cannot be negative")


def _validate_non_empty_id(policy_id: str) -> None:
    if not isinstance(policy_id, str) or not policy_id:
        raise ValueError("Policy ID cannot be empty")


def _validate_pricing_inputs(subtotal_cents: int, item_count: int) -> None:
    _validate_int_non_negative(subtotal_cents, "subtotal_cents")
    _validate_int_non_negative(item_count, "item_count")


class IPromotionPolicy(Protocol):
    """Structural interface for promotion discount policies (MC3)."""

    @property
    def policy_id(self) -> str: ...

    def describe(self) -> str: ...

    def calculate_discount_cents(self, subtotal_cents: int, item_count: int) -> int: ...


class IShippingFeePolicy(Protocol):
    """Structural interface for shipping fee policies (MC3)."""

    @property
    def policy_id(self) -> str: ...

    def describe(self) -> str: ...

    def calculate_shipping_fee_cents(self, subtotal_cents: int, item_count: int) -> int: ...


@dataclass(frozen=True, slots=True)
class PercentagePromotionPolicy:
    """Invariant: policy_id non-empty and 1 <= discount_percent <= 90."""

    policy_id: str
    discount_percent: int

    def __post_init__(self) -> None:
        _validate_non_empty_id(self.policy_id)
        if isinstance(self.discount_percent, bool) or not isinstance(self.discount_percent, int):
            raise TypeError("discount_percent must be an int")
        if self.discount_percent < 1 or self.discount_percent > 90:
            raise ValueError("Percentage discount must be between 1 and 90")

    def describe(self) -> str:
        return f"PercentageDiscount({self.policy_id}: {self.discount_percent}%)"

    def calculate_discount_cents(self, subtotal_cents: int, item_count: int) -> int:
        _validate_pricing_inputs(subtotal_cents, item_count)
        return (subtotal_cents * self.discount_percent) // 100


@dataclass(frozen=True, slots=True)
class BulkTierPromotionPolicy:
    """Invariant: policy_id non-empty, min_item_count >= 2, 1 <= discount_percent <= 90."""

    policy_id: str
    min_item_count: int
    discount_percent: int

    def __post_init__(self) -> None:
        _validate_non_empty_id(self.policy_id)
        if isinstance(self.min_item_count, bool) or not isinstance(self.min_item_count, int):
            raise TypeError("min_item_count must be an int")
        if self.min_item_count < 2:
            raise ValueError("Bulk tier minimum item count must be >= 2")
        if isinstance(self.discount_percent, bool) or not isinstance(self.discount_percent, int):
            raise TypeError("discount_percent must be an int")
        if self.discount_percent < 1 or self.discount_percent > 90:
            raise ValueError("Bulk tier discount percent must be between 1 and 90")

    def describe(self) -> str:
        return (
            f"BulkTierDiscount({self.policy_id}: >={self.min_item_count} "
            f"items -> {self.discount_percent}%)"
        )

    def calculate_discount_cents(self, subtotal_cents: int, item_count: int) -> int:
        _validate_pricing_inputs(subtotal_cents, item_count)
        if item_count < self.min_item_count:
            return 0
        return (subtotal_cents * self.discount_percent) // 100


@dataclass(frozen=True, slots=True)
class CappedPercentagePromotionPolicy:
    """Invariant: policy_id non-empty, 1 <= discount_percent <= 90, max_discount_cents > 0."""

    policy_id: str
    discount_percent: int
    max_discount_cents: int

    def __post_init__(self) -> None:
        _validate_non_empty_id(self.policy_id)
        if isinstance(self.discount_percent, bool) or not isinstance(self.discount_percent, int):
            raise TypeError("discount_percent must be an int")
        if self.discount_percent < 1 or self.discount_percent > 90:
            raise ValueError("Capped percentage discount must be between 1 and 90")
        if isinstance(self.max_discount_cents, bool) or not isinstance(self.max_discount_cents, int):
            raise TypeError("max_discount_cents must be an int")
        if self.max_discount_cents <= 0:
            raise ValueError("Maximum discount cap must be positive")

    def describe(self) -> str:
        return (
            f"CappedPercentagePromo({self.policy_id}: "
            f"{self.discount_percent}% cap={self.max_discount_cents})"
        )

    def calculate_discount_cents(self, subtotal_cents: int, item_count: int) -> int:
        _validate_pricing_inputs(subtotal_cents, item_count)
        raw_discount = (subtotal_cents * self.discount_percent) // 100
        return min(subtotal_cents, min(raw_discount, self.max_discount_cents))


@dataclass(frozen=True, slots=True)
class ExpressShippingPolicy:
    """Invariant: policy_id non-empty, base_fee_cents >= 0, per_item_fee_cents >= 0."""

    policy_id: str
    base_fee_cents: int
    per_item_fee_cents: int

    def __post_init__(self) -> None:
        _validate_non_empty_id(self.policy_id)
        _validate_int_non_negative(self.base_fee_cents, "base_fee_cents")
        _validate_int_non_negative(self.per_item_fee_cents, "per_item_fee_cents")

    def describe(self) -> str:
        return (
            f"ExpressShipping({self.policy_id}: base={self.base_fee_cents}, "
            f"perItem={self.per_item_fee_cents})"
        )

    def calculate_shipping_fee_cents(self, subtotal_cents: int, item_count: int) -> int:
        _validate_pricing_inputs(subtotal_cents, item_count)
        return self.base_fee_cents + self.per_item_fee_cents * item_count


def calculate_order_total(
    subtotal: Money,
    item_count: int,
    promo: IPromotionPolicy | None = None,
    shipping: IShippingFeePolicy | None = None,
) -> Money:
    """Pure polymorphic pricing calculation matching Order::recalculateTotals() contract."""
    _validate_int_non_negative(item_count, "item_count")

    discount_amount = 0
    if promo is not None:
        raw_discount = promo.calculate_discount_cents(subtotal.amount, item_count)
        if raw_discount < 0:
            raise ValueError("Promotion policy returned negative discount")
        discount_amount = min(raw_discount, subtotal.amount)

    discounted = subtotal.amount - discount_amount

    shipping_fee = 0
    if shipping is not None:
        shipping_fee = shipping.calculate_shipping_fee_cents(discounted, item_count)
        if shipping_fee < 0:
            raise ValueError("Shipping policy returned negative fee")

    return Money(discounted + shipping_fee, subtotal.currency)
