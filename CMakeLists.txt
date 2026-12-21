cmake_minimum_required(VERSION 3.20)

project(ecommerce_oop_dsa VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(ENABLE_WERROR "Treat compiler warnings as errors" OFF)

add_library(project_warnings INTERFACE)
target_compile_features(project_warnings INTERFACE cxx_std_17)
target_compile_options(project_warnings INTERFACE
    -Wall
    -Wextra
    -Wpedantic
)

if(ENABLE_WERROR)
    target_compile_options(project_warnings INTERFACE -Werror)
endif()

if(ENABLE_SANITIZERS)
    target_compile_options(project_warnings INTERFACE -g -O1 -fno-omit-frame-pointer -fsanitize=address,undefined)
    target_link_options(project_warnings INTERFACE -fsanitize=address,undefined)
endif()

# Layer targets reflecting the 3-tier unified architecture
add_library(domain_core STATIC
    src/domain/Money.cpp
    src/domain/Sku.cpp
    src/domain/Quantity.cpp
    src/domain/Product.cpp
    src/domain/Inventory.cpp
    src/domain/Observers.cpp
    src/domain/PolicyFactory.cpp
    src/domain/Order.cpp
    src/domain/StockReservation.cpp
    src/domain/OrderService.cpp
    src/domain/UndoCommand.cpp
    src/domain/PricingPolicies.cpp
    src/domain/ReportExporter.cpp
)
target_include_directories(domain_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(domain_core PRIVATE project_warnings)

add_library(dsa_core STATIC
    src/dsa/Trie.cpp
)
target_include_directories(dsa_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(dsa_core PRIVATE project_warnings)

add_library(infrastructure_layer STATIC
    src/infrastructure/CsvStorage.cpp
    src/infrastructure/FileAuditLogger.cpp
    src/infrastructure/SystemClock.cpp
)
target_include_directories(infrastructure_layer PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(infrastructure_layer PRIVATE project_warnings)

add_library(presentation_layer STATIC
    src/presentation/ConsoleCli.cpp
)
target_include_directories(presentation_layer PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(presentation_layer PUBLIC
    domain_core
    dsa_core
)
target_link_libraries(presentation_layer PRIVATE project_warnings)

# Main CLI application (Composition Root)
add_executable(ecommerce_app
    src/main.cpp
)
target_link_libraries(ecommerce_app PRIVATE
    project_warnings
    presentation_layer
    domain_core
    dsa_core
    infrastructure_layer
)

# Automated unit test harness
enable_testing()
add_executable(ecommerce_tests
    tests/test_runner.cpp
)
target_include_directories(ecommerce_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/tests")
target_link_libraries(ecommerce_tests PRIVATE
    project_warnings
    domain_core
    dsa_core
    infrastructure_layer
)
add_test(NAME core_smoke_tests COMMAND ecommerce_tests)

# --- Duoc (MC1 / SR2) ---
add_executable(test_inventory_invariants
    tests/oop/test_inventory_invariants.cpp
)
target_include_directories(test_inventory_invariants PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/tests")
target_link_libraries(test_inventory_invariants PRIVATE
    project_warnings
    domain_core
)
add_test(NAME test_inventory_invariants COMMAND test_inventory_invariants)

add_executable(test_hashtable_ro5
    tests/dsa/test_hashtable_ro5.cpp
)
target_link_libraries(test_hashtable_ro5 PRIVATE
    project_warnings
    domain_core
    dsa_core
)
add_test(NAME test_hashtable_ro5 COMMAND test_hashtable_ro5)

add_executable(test_batch_dedup
    tests/dsa/test_batch_dedup.cpp
)
target_link_libraries(test_batch_dedup PRIVATE
    project_warnings
    domain_core
    dsa_core
)
add_test(NAME test_batch_dedup COMMAND test_batch_dedup)

# --- Long (SR4) ---
add_executable(test_observers
    tests/oop/test_observers.cpp
)
target_include_directories(test_observers PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/tests")
target_link_libraries(test_observers PRIVATE
    project_warnings
    domain_core
)
add_test(NAME test_observers COMMAND test_observers)

add_executable(test_trie_ro5
    tests/dsa/test_trie_ro5.cpp
)
target_link_libraries(test_trie_ro5 PRIVATE
    project_warnings
    dsa_core
)
add_test(NAME test_trie_ro5 COMMAND test_trie_ro5)

# --- Dat (SR5 / MC2 RAII & Fakes) ---
add_executable(test_raii_storage
    tests/oop/test_raii_storage.cpp
)
target_include_directories(test_raii_storage PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/tests")
target_link_libraries(test_raii_storage PRIVATE
    project_warnings
    domain_core
    infrastructure_layer
)
add_test(NAME test_raii_storage COMMAND test_raii_storage)

add_executable(test_reservation_expiry_fake
    tests/oop/test_reservation_expiry_fake.cpp
)
target_include_directories(test_reservation_expiry_fake PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/tests")
target_link_libraries(test_reservation_expiry_fake PRIVATE
    project_warnings
    domain_core
)
add_test(NAME test_reservation_expiry_fake COMMAND test_reservation_expiry_fake)

add_executable(test_circular_buffer_ro5
    tests/dsa/test_circular_buffer_ro5.cpp
)
target_link_libraries(test_circular_buffer_ro5 PRIVATE
    project_warnings
    dsa_core
)
add_test(NAME test_circular_buffer_ro5 COMMAND test_circular_buffer_ro5)

# --- Hao (MC2 / MC2a / SR1) ---
add_executable(test_lifecycle_mc2
    tests/oop/test_lifecycle_mc2.cpp
)
target_include_directories(test_lifecycle_mc2 PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/tests")
target_link_libraries(test_lifecycle_mc2 PRIVATE
    project_warnings
    domain_core
    dsa_core
)
add_test(NAME test_lifecycle_mc2 COMMAND test_lifecycle_mc2)

add_executable(test_dual_stack_ro5
    tests/dsa/test_dual_stack_ro5.cpp
)
target_link_libraries(test_dual_stack_ro5 PRIVATE
    project_warnings
    dsa_core
)
add_test(NAME test_dual_stack_ro5 COMMAND test_dual_stack_ro5)

add_executable(test_indexed_heap_ro5
    tests/dsa/test_indexed_heap_ro5.cpp
)
target_link_libraries(test_indexed_heap_ro5 PRIVATE
    project_warnings
    dsa_core
)
add_test(NAME test_indexed_heap_ro5 COMMAND test_indexed_heap_ro5)

# --- Han (MC3 / MC2b / SR3) ---
add_executable(test_mc3_policies
    tests/oop/test_mc3_policies.cpp
)
target_link_libraries(test_mc3_policies PRIVATE
    project_warnings
    domain_core
    dsa_core
)
add_test(NAME test_mc3_policies COMMAND test_mc3_policies)

add_executable(test_sort_range
    tests/dsa/test_sort_range.cpp
)
target_link_libraries(test_sort_range PRIVATE
    project_warnings
    domain_core
    dsa_core
)
add_test(NAME test_sort_range COMMAND test_sort_range)

# Performance benchmark runners (10k vs 50k vs 100k+ records)
add_executable(ecommerce_bench
    benchmarks/bench_main.cpp
)
target_include_directories(ecommerce_bench PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(ecommerce_bench PRIVATE
    project_warnings
    domain_core
    dsa_core
    infrastructure_layer
)

add_executable(bench_lookup
    benchmarks/bench_lookup.cpp
)
target_link_libraries(bench_lookup PRIVATE
    project_warnings
    domain_core
    dsa_core
)

add_executable(bench_trie
    benchmarks/bench_trie.cpp
)
target_link_libraries(bench_trie PRIVATE
    project_warnings
    dsa_core
)

add_executable(bench_circular_buffer
    benchmarks/bench_circular_buffer.cpp
    benchmarks/DataGenerator.cpp
)
target_include_directories(bench_circular_buffer PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(bench_circular_buffer PRIVATE
    project_warnings
    domain_core
    dsa_core
    infrastructure_layer
)

add_executable(bench_heap
    benchmarks/bench_heap.cpp
)
target_link_libraries(bench_heap PRIVATE
    project_warnings
    domain_core
    dsa_core
)

add_executable(bench_range_query
    benchmarks/bench_range_query.cpp
)
target_link_libraries(bench_range_query PRIVATE
    project_warnings
    dsa_core
)
