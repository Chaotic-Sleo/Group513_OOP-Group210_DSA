"""Immutable Money Value Object translated from C++ src/domain/Money.{hpp,cpp}.

Contract invariants:
- amount is a strict int (bool rejected), never negative (amount >= 0).
- currency is ASCII-whitespace trimmed, uppercased, and restricted to {"VND", "USD"}.
- Value equality (== / !=) and hashing (__hash__) use (amount, currency).
- Ordering (<, <=, >, >=) and arithmetic (+, -) reject mismatched currencies.
- Subtraction never produces a negative amount.
"""

from __future__ import annotations

from dataclasses import dataclass

SUPPORTED_CURRENCIES: frozenset[str] = frozenset({"VND", "USD"})


def _require_strict_int(value: int, field_name: str) -> int:
    # In Python, bool is a subclass of int (isinstance(True, int) is True).
    if isinstance(value, bool) or not isinstance(value, int):
        raise TypeError(f"{field_name} must be an int (bool is not allowed)")
    return value


def _normalize_currency(raw: str) -> str:
    if not isinstance(raw, str):
        raise TypeError("currency must be a str")
    start = 0
    end = len(raw)
    while start < end and raw[start] in " \t\n\r\v\f":
        start += 1
    while end > start and raw[end - 1] in " \t\n\r\v\f":
        end -= 1
    normalized = raw[start:end].upper()
    if normalized not in SUPPORTED_CURRENCIES:
        raise ValueError("Unsupported currency (must be VND or USD)")
    return normalized


@dataclass(frozen=True, slots=True)
class Money:
    """Immutable monetary value in smallest integer unit (VND dong / USD cents)."""

    amount: int
    currency: str = "VND"

    def __post_init__(self) -> None:
        _require_strict_int(self.amount, "amount")
        if self.amount < 0:
            raise ValueError("Money amount cannot be negative")
        normalized = _normalize_currency(self.currency)
        object.__setattr__(self, "currency", normalized)

    def is_zero(self) -> bool:
        return self.amount == 0

    def multiply(self, factor: int) -> Money:
        _require_strict_int(factor, "factor")
        if factor < 0:
            raise ValueError("Money multiplication factor cannot be negative")
        return Money(self.amount * factor, self.currency)

    def format(self) -> str:
        return f"{self.amount} {self.currency}"

    def _require_same_currency(self, other: Money) -> None:
        if self.currency != other.currency:
            raise ValueError("Currency mismatch in Money operation")

    def __lt__(self, other: object) -> bool:
        if not isinstance(other, Money):
            return NotImplemented
        self._require_same_currency(other)
        return self.amount < other.amount

    def __le__(self, other: object) -> bool:
        if not isinstance(other, Money):
            return NotImplemented
        self._require_same_currency(other)
        return self.amount <= other.amount

    def __gt__(self, other: object) -> bool:
        if not isinstance(other, Money):
            return NotImplemented
        self._require_same_currency(other)
        return self.amount > other.amount

    def __ge__(self, other: object) -> bool:
        if not isinstance(other, Money):
            return NotImplemented
        self._require_same_currency(other)
        return self.amount >= other.amount

    def __add__(self, other: object) -> Money:
        if not isinstance(other, Money):
            return NotImplemented
        self._require_same_currency(other)
        return Money(self.amount + other.amount, self.currency)

    def __sub__(self, other: object) -> Money:
        if not isinstance(other, Money):
            return NotImplemented
        self._require_same_currency(other)
        if self.amount < other.amount:
            raise ValueError("Money subtraction cannot produce negative amount")
        return Money(self.amount - other.amount, self.currency)
