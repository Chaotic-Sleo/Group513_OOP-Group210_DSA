#ifndef INFRASTRUCTURE_SYSTEM_CLOCK_HPP
#define INFRASTRUCTURE_SYSTEM_CLOCK_HPP

#include <cstdint>

#include "domain/ports/IClock.hpp"

namespace infrastructure {

// Real wall-clock adapter implementing domain::ports::IClock via std::chrono::system_clock.
class SystemClock final : public domain::ports::IClock {
public:
    std::int64_t nowEpochSeconds() const override;
};

}  // namespace infrastructure

#endif  // INFRASTRUCTURE_SYSTEM_CLOCK_HPP
