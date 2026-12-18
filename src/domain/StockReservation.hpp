#ifndef DOMAIN_STOCK_RESERVATION_HPP
#define DOMAIN_STOCK_RESERVATION_HPP

#include <cstdint>
#include <string>

#include "domain/Quantity.hpp"
#include "domain/Sku.hpp"
#include "domain/ports/IAuditLogger.hpp"
#include "domain/ports/IClock.hpp"

namespace domain {

enum class ReservationState {
    Active,
    Committed,
    Released,
    Expired
};

// MC2 Lifecycle & Unique Ownership Entity:
// Non-copyable and non-movable because each hold belongs to a single reservation token
// tracked on the timeline and logged via non-owning IAuditLogger* + IClock*.
// Invariant:
//   !reservationId_.empty() && !orderId_.empty() && !sku_.value().empty() &&
//   !quantity_.isZero() && createdAtEpoch_ >= 0 && expiresAtEpoch_ >= createdAtEpoch_ &&
//   clock_ != nullptr && auditLogger_ != nullptr.
class StockReservation {
public:
    StockReservation(std::string reservationId,
                     std::string orderId,
                     Sku sku,
                     Quantity quantity,
                     std::int64_t createdAtEpoch,
                     std::int64_t expiresAtEpoch,
                     const ports::IClock& clock,
                     ports::IAuditLogger& auditLogger);

    ~StockReservation();

    StockReservation(const StockReservation&) = delete;
    StockReservation& operator=(const StockReservation&) = delete;
    StockReservation(StockReservation&&) = delete;
    StockReservation& operator=(StockReservation&&) = delete;

    bool keepsPromise() const;

    const std::string& reservationId() const { return reservationId_; }
    const std::string& orderId() const { return orderId_; }
    const Sku& sku() const { return sku_; }
    const Quantity& quantity() const { return quantity_; }
    std::int64_t createdAtEpoch() const { return createdAtEpoch_; }
    std::int64_t expiresAtEpoch() const { return expiresAtEpoch_; }
    ReservationState state() const { return state_; }

    bool isActive() const { return state_ == ReservationState::Active; }
    bool isExpiredAt(std::int64_t currentEpoch) const {
        return state_ == ReservationState::Active && currentEpoch > expiresAtEpoch_;
    }

    // One-way transitions from Active -> terminal state; reject any double transition.
    void commit();
    void release();
    void expire();

private:
    void logLifecycleEvent(const std::string& action, const std::string& detail);

    std::string reservationId_;
    std::string orderId_;
    Sku sku_;
    Quantity quantity_;
    std::int64_t createdAtEpoch_;
    std::int64_t expiresAtEpoch_;
    ReservationState state_;
    const ports::IClock* clock_;          // Non-owning port pointer
    ports::IAuditLogger* auditLogger_;    // Non-owning port pointer
};

}  // namespace domain

#endif  // DOMAIN_STOCK_RESERVATION_HPP
