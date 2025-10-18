# CMake configuration for SCD4XPlus tests

cmake_minimum_required(VERSION 3.16)

# -------------------- GoogleTest (via git submodule) --------------------
# Expect googletest checked out at libs/googletest
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
add_subdirectory(${CMAKE_SOURCE_DIR}/libs/googletest ${CMAKE_BINARY_DIR}/libs/googletest)

# -------------------- Include Directories --------------------
include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/mock
    ${CMAKE_SOURCE_DIR}/include
)

# -------------------- Test Executables --------------------

# Test: Core functionality
add_executable(test_core_functionality
    test_core_functionality.cpp
)

target_link_libraries(test_core_functionality
    PRIVATE
        SCD4XPlus
        gtest_main
        gmock_main
)

# Test: Error handling
add_executable(test_error_handling
    test_error_handling.cpp
)

target_link_libraries(test_error_handling
    PRIVATE
        SCD4XPlus
        gtest_main
        gmock_main
)

# -------------------- Register Tests with CTest --------------------
include(GoogleTest)
gtest_discover_tests(test_core_functionality)
gtest_discover_tests(test_error_handling)

