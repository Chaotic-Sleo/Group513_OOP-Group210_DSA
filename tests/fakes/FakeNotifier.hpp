#ifndef TESTS_FAKES_FAKE_NOTIFIER_HPP
#define TESTS_FAKES_FAKE_NOTIFIER_HPP

#include <stdexcept>
#include <string>
#include <vector>

#include "domain/ports/INotifier.hpp"

namespace tests::fakes {

struct SentRecord {
    std::string recipient;
    std::string message;
};

// Hand-written Fake implementing domain::ports::INotifier for automated unit tests (no real I/O).
class FakeNotifier : public domain::ports::INotifier {
public:
    FakeNotifier() : shouldFail_(false) {}

    void send(const std::string& recipient, const std::string& message) override {
        if (shouldFail_) {
            throw std::runtime_error("Simulated notifier delivery failure");
        }
        records_.push_back({recipient, message});
    }

    void setShouldFail(bool fail) { shouldFail_ = fail; }
    int count() const { return static_cast<int>(records_.size()); }

    const std::string& lastRecipient() const { return records_.back().recipient; }
    const std::string& lastMessage() const { return records_.back().message; }
    void clear() { records_.clear(); }

private:
    std::vector<SentRecord> records_;
    bool shouldFail_;
};

}  // namespace tests::fakes

#endif  // TESTS_FAKES_FAKE_NOTIFIER_HPP
