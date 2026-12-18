#include "infrastructure/SystemClock.hpp"

#include <chrono>

namespace infrastructure {

std::int64_t SystemClock::nowEpochSeconds() const {
    const auto now = std::chrono::system_clock::now();
    const auto secs = std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch());
    return secs.count() >= 0 ? static_cast<std::int64_t>(secs.count()) : 0;
}

}  // namespace infrastructure
