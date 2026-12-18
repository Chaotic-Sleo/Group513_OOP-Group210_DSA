#ifndef TESTS_FAKES_FAKE_CLOCK_HPP
#define TESTS_FAKES_FAKE_CLOCK_HPP

#include <cstdint>
#include <stdexcept>

#include "domain/ports/IClock.hpp"

namespace tests::fakes {

// Hand-written deterministic FakeClock implementing domain::ports::IClock.
// Allows instant time-travel testing (e.g. 15-minute reservation expiry) without real sleep().
class FakeClock final : public domain::ports::IClock {
public:
    explicit FakeClock(std::int64_t initialEpochSeconds = 1700000000)
        : currentEpochSeconds_(initialEpochSeconds) {
        if (currentEpochSeconds_ < 0) {
            throw std::invalid_argument("FakeClock initial timestamp cannot be negative");
        }
    }

    std::int64_t nowEpochSeconds() const override { return currentEpochSeconds_; }

    void setEpochSeconds(std::int64_t epochSeconds) {
        if (epochSeconds < 0) {
            throw std::invalid_argument("FakeClock timestamp cannot be negative");
        }
        currentEpochSeconds_ = epochSeconds;
    }

    void advanceSeconds(std::int64_t deltaSeconds) {
        if (deltaSeconds < 0) {
            throw std::invalid_argument("FakeClock cannot advance backwards");
        }
        currentEpochSeconds_ += deltaSeconds;
    }

    void advanceMinutes(std::int64_t deltaMinutes) {
        if (deltaMinutes < 0) {
            throw std::invalid_argument("FakeClock cannot advance backwards");
        }
        currentEpochSeconds_ += deltaMinutes * 60;
    }

private:
    std::int64_t currentEpochSeconds_;
};

}  // namespace tests::fakes

#endif  // TESTS_FAKES_FAKE_CLOCK_HPP
