#include <iostream>
#include <stdexcept>
#include <string>

namespace test_harness {

inline int g_failures = 0;
inline int g_passed = 0;

inline void check(bool condition, const char* expr, const char* file, int line) {
    if (!condition) {
        ++g_failures;
        std::cerr << "[FAIL] " << file << ":" << line << " -> " << expr << '\n';
    } else {
        ++g_passed;
    }
}

}  // namespace test_harness

#define ASSERT_TRUE(expr) ::test_harness::check(static_cast<bool>(expr), #expr, __FILE__, __LINE__)
#define ASSERT_EQ(a, b) ::test_harness::check((a) == (b), #a " == " #b, __FILE__, __LINE__)
#define ASSERT_THROWS(stmt, ExType)                                                      \
    do {                                                                                 \
        bool caught = false;                                                             \
        try {                                                                            \
            stmt;                                                                        \
        } catch (const ExType&) {                                                        \
            caught = true;                                                               \
        }                                                                                \
        ::test_harness::check(caught, #stmt " throws " #ExType, __FILE__, __LINE__);     \
    } while (false)

namespace {

void test_harness_smoke() {
    ASSERT_TRUE(1 + 1 == 2);
    ASSERT_EQ(std::string("sku"), std::string("sku"));
    ASSERT_THROWS(throw std::invalid_argument("sample"), std::invalid_argument);
}

}  // namespace

int main() {
    test_harness_smoke();
    std::cout << "[Tests] Passed assertions: " << ::test_harness::g_passed
              << ", Failed: " << ::test_harness::g_failures << '\n';
    return ::test_harness::g_failures == 0 ? 0 : 1;
}
