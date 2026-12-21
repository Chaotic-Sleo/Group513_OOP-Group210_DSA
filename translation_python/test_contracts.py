"""Contract parity unit tests for Python 3.12+ Money & MC3 policies."""

from __future__ import annotations

import dataclasses
import unittest

from translation_python.money import Money
from translation_python.policies import (
    BulkTierPromotionPolicy,
    CappedPercentagePromotionPolicy,
    ExpressShippingPolicy,
    IPromotionPolicy,
    PercentagePromotionPolicy,
    calculate_order_total,
)


class _WeekendFlashPromo:
    """Ad-hoc structural implementation proving Protocol OCP without modifying caller."""

    def __init__(self, policy_id: str, flat_off: int) -> None:
        self.policy_id = policy_id
        self._flat_off = flat_off

    def describe(self) -> str:
        return f"WeekendFlash({self.policy_id}: -{self._flat_off})"

    def calculate_discount_cents(self, subtotal_cents: int, item_count: int) -> int:
        if subtotal_cents < 0 or item_count < 0:
            raise ValueError("Inputs cannot be negative")
        return min(subtotal_cents, self._flat_off)


class TestMoneyContract(unittest.TestCase):
    def test_normalization_and_value_equality(self) -> None:
        a = Money(150000, "  vnd \t")
        b = Money(150000, "VND")
        c = Money(150000, "usd")
        self.assertEqual(a, b)
        self.assertEqual(hash(a), hash(b))
        self.assertNotEqual(a, c)
        self.assertEqual(a.format(), "150000 VND")
        self.assertEqual(len({a, b, c}), 2)

    def test_immutability_and_zero(self) -> None:
        m = Money(0, "USD")
        self.assertTrue(m.is_zero())
        with self.assertRaises(dataclasses.FrozenInstanceError):
            m.amount = 10  # type: ignore[misc]

    def test_invalid_inputs_rejected(self) -> None:
        with self.assertRaises(ValueError):
            Money(-1, "VND")
        with self.assertRaises(ValueError):
            Money(100, "EUR")
        with self.assertRaises(TypeError):
            Money(True, "VND")  # bool is subclass of int — must reject
        with self.assertRaises(TypeError):
            Money(100, "VND").multiply(False)

    def test_arithmetic_and_ordering(self) -> None:
        a = Money(500, "USD")
        b = Money(300, "USD")
        self.assertEqual(a + b, Money(800, "USD"))
        self.assertEqual(a - b, Money(200, "USD"))
        self.assertEqual(b.multiply(3), Money(900, "USD"))
        self.assertTrue(b < a)
        self.assertTrue(a >= b)
        self.assertTrue(b <= b)
        self.assertTrue(a > b)
        with self.assertRaises(ValueError):
            _ = b - a
        with self.assertRaises(ValueError):
            _ = a + Money(100, "VND")
        with self.assertRaises(ValueError):
            _ = a < Money(100, "VND")


class TestPoliciesContract(unittest.TestCase):
    def test_percentage_policy(self) -> None:
        promo = PercentagePromotionPolicy("P10", 10)
        self.assertEqual(promo.calculate_discount_cents(100000, 2), 10000)
        self.assertEqual(promo.calculate_discount_cents(99, 1), 9)
        with self.assertRaises(ValueError):
            PercentagePromotionPolicy("", 10)
        with self.assertRaises(ValueError):
            PercentagePromotionPolicy("BAD", 0)
        with self.assertRaises(ValueError):
            PercentagePromotionPolicy("BAD", 91)

    def test_bulk_tier_policy(self) -> None:
        promo = BulkTierPromotionPolicy("BULK15", 3, 15)
        self.assertEqual(promo.calculate_discount_cents(200000, 2), 0)
        self.assertEqual(promo.calculate_discount_cents(200000, 3), 30000)
        with self.assertRaises(ValueError):
            BulkTierPromotionPolicy("BAD", 1, 10)

    def test_capped_percentage_policy(self) -> None:
        promo = CappedPercentagePromotionPolicy("CAP20", 20, 50000)
        self.assertEqual(promo.calculate_discount_cents(100000, 1), 20000)
        self.assertEqual(promo.calculate_discount_cents(1000000, 1), 50000)
        self.assertEqual(promo.calculate_discount_cents(10000, 1), 2000)
        with self.assertRaises(ValueError):
            CappedPercentagePromotionPolicy("BAD", 20, 0)

    def test_express_shipping_policy(self) -> None:
        ship = ExpressShippingPolicy("EXP", 30000, 5000)
        self.assertEqual(ship.calculate_shipping_fee_cents(500000, 0), 30000)
        self.assertEqual(ship.calculate_shipping_fee_cents(500000, 4), 50000)
        with self.assertRaises(ValueError):
            ExpressShippingPolicy("BAD", -1, 100)
        with self.assertRaises(ValueError):
            ship.calculate_shipping_fee_cents(-1, 1)

    def test_polymorphic_lsp_and_ocp_order_total(self) -> None:
        subtotal = Money(500000, "VND")
        shipping = ExpressShippingPolicy("EXP", 25000, 5000)
        promos: list[IPromotionPolicy] = [
            PercentagePromotionPolicy("P10", 10),
            BulkTierPromotionPolicy("B15", 3, 15),
            CappedPercentagePromotionPolicy("C20", 20, 60000),
            _WeekendFlashPromo("WKND", 40000),
        ]
        expected_totals = [
            450000 + 40000,
            425000 + 40000,
            440000 + 40000,
            460000 + 40000,
        ]
        for promo, expected in zip(promos, expected_totals, strict=True):
            total = calculate_order_total(subtotal, 3, promo=promo, shipping=shipping)
            self.assertEqual(total, Money(expected, "VND"))

    def test_extreme_discount_clamped_to_zero_subtotal(self) -> None:
        total = calculate_order_total(
            Money(10000, "VND"),
            1,
            promo=_WeekendFlashPromo("MEGA", 99999),
            shipping=ExpressShippingPolicy("EXP", 5000, 0),
        )
        self.assertEqual(total, Money(5000, "VND"))


if __name__ == "__main__":
    unittest.main()
