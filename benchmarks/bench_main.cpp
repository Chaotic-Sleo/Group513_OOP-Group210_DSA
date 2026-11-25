#include <chrono>
#include <iostream>

int main() {
    const auto start = std::chrono::steady_clock::now();
    volatile long long checksum = 0;
    for (int i = 0; i < 10000; ++i) {
        checksum += i;
    }
    const auto end = std::chrono::steady_clock::now();
    const auto elapsed_us =
        std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();

    std::cout << "{\"status\":\"skeleton\",\"sample_n\":10000,\"elapsed_us\":" << elapsed_us
              << "}\n";
    return 0;
}
