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
    -Wshadow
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
    src/domain/Order.cpp
    src/domain/StockReservation.cpp
    src/domain/OrderService.cpp
    src/domain/UndoCommand.cpp
)
target_include_directories(domain_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(domain_core PRIVATE project_warnings)

add_library(dsa_core INTERFACE)
target_include_directories(dsa_core INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/src")

add_library(infrastructure_layer INTERFACE)
target_include_directories(infrastructure_layer INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/src")

# Main CLI application (Composition Root)
add_executable(ecommerce_app
    src/main.cpp
)
target_link_libraries(ecommerce_app PRIVATE
    project_warnings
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

# Performance benchmark runner (10k vs 50k vs 100k records)
add_executable(ecommerce_bench
    benchmarks/bench_main.cpp
)
target_link_libraries(ecommerce_bench PRIVATE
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
