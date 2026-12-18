#include "domain/StockReservation.hpp"

#include <cassert>
#include <stdexcept>
#include <utility>

namespace domain {

StockReservation::StockReservation(std::string reservationId,
                                   std::string orderId,
                                   Sku sku,
                                   Quantity quantity,
                                   std::int64_t createdAtEpoch,
                                   std::int64_t expiresAtEpoch,
                                   const ports::IClock& clock,
                                   ports::IAuditLogger& auditLogger)
    : reservationId_(std::move(reservationId)),
      orderId_(std::move(orderId)),
      sku_(std::move(sku)),
      quantity_(quantity),
      createdAtEpoch_(createdAtEpoch),
      expiresAtEpoch_(expiresAtEpoch),
      state_(ReservationState::Active),
      clock_(&clock),
      auditLogger_(&auditLogger) {
    if (reservationId_.empty()) {
        throw std::invalid_argument("Reservation ID cannot be empty");
    }
    if (orderId_.empty()) {
        throw std::invalid_argument("Reservation orderId cannot be empty");
    }
    if (quantity_.isZero()) {
        throw std::invalid_argument("Reservation quantity must be positive");
    }
    if (createdAtEpoch_ < 0 || expiresAtEpoch_ < createdAtEpoch_) {
        throw std::invalid_argument("Reservation timestamps are invalid");
    }
    assert(keepsPromise());
    logLifecycleEvent(
        "RESERVATION_CREATED",
        "order=" + orderId_ + ",sku=" + sku_.value() + ",qty=" + std::to_string(quantity_.value()));
}

StockReservation::~StockReservation() {
    try {
        std::string finalStateStr = "Active";
        if (state_ == ReservationState::Committed) {
            finalStateStr = "Committed";
        } else if (state_ == ReservationState::Released) {
            finalStateStr = "Released";
        } else if (state_ == ReservationState::Expired) {
            finalStateStr = "Expired";
        }
        logLifecycleEvent(
            "RESERVATION_DESTROYED",
            "order=" + orderId_ + ",sku=" + sku_.value() + ",state=" + finalStateStr);
    } catch (...) {
        // Destructors must never throw exceptions.
    }
}

bool StockReservation::keepsPromise() const {
    return !reservationId_.empty() &&
           !orderId_.empty() &&
           !sku_.value().empty() &&
           !quantity_.isZero() &&
           createdAtEpoch_ >= 0 &&
           expiresAtEpoch_ >= createdAtEpoch_ &&
           clock_ != nullptr &&
           auditLogger_ != nullptr;
}

void StockReservation::commit() {
    if (state_ != ReservationState::Active) {
        throw std::logic_error("StockReservation::commit requires Active state");
    }
    state_ = ReservationState::Committed;
    logLifecycleEvent(
        "RESERVATION_COMMITTED",
        "order=" + orderId_ + ",sku=" + sku_.value() + ",qty=" + std::to_string(quantity_.value()));
    assert(keepsPromise());
}

void StockReservation::release() {
    if (state_ != ReservationState::Active) {
        throw std::logic_error("StockReservation::release requires Active state");
    }
    state_ = ReservationState::Released;
    logLifecycleEvent(
        "RESERVATION_RELEASED",
        "order=" + orderId_ + ",sku=" + sku_.value() + ",qty=" + std::to_string(quantity_.value()));
    assert(keepsPromise());
}

void StockReservation::expire() {
    if (state_ != ReservationState::Active) {
        throw std::logic_error("StockReservation::expire requires Active state");
    }
    state_ = ReservationState::Expired;
    logLifecycleEvent(
        "RESERVATION_EXPIRED",
        "order=" + orderId_ + ",sku=" + sku_.value() + ",qty=" + std::to_string(quantity_.value()));
    assert(keepsPromise());
}

void StockReservation::logLifecycleEvent(const std::string& action, const std::string& detail) {
    const std::int64_t now = clock_->nowEpochSeconds();
    auditLogger_->record(
        ports::AuditEntry(now < 0 ? 0 : now, "OrderService", action, reservationId_, detail));
}

}  // namespace domain
