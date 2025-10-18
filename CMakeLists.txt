# CMake minimum version required
cmake_minimum_required(VERSION 3.16)

# project name, version and language
project(SCD4XPlus VERSION 1.0.0 LANGUAGES CXX C)

# set the C++ standard to 17, and set it as a required standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# -------------------- dependency management (Submodules) --------------------

#  add expected submodule
set(EXPECTED_BUILD_TESTS OFF CACHE BOOL "")
add_subdirectory(libs/expected)

add_library(sensirion_scd4x_driver STATIC
    libs/embedded-i2c-scd4x/scd4x_i2c.c
    libs/embedded-i2c-scd4x/sensirion_common.c
    libs/embedded-i2c-scd4x/sensirion_i2c.c
)

# Force-exclude the official HAL C implementation from any accidental build/link
# We keep the source in the tree but mark it as header-only so it never compiles
set_source_files_properties(
    ${CMAKE_CURRENT_SOURCE_DIR}/libs/embedded-i2c-scd4x/sensirion_i2c_hal.c
    PROPERTIES HEADER_FILE_ONLY TRUE
)

target_include_directories(sensirion_scd4x_driver PUBLIC
    libs/embedded-i2c-scd4x
)

# -------------------- define the core library SCD4XPlus --------------------

#  add the library target
add_library(SCD4XPlus
    src/SCD4XPlus.cpp
    src/scd4x_hal_bridge.cpp
)

#  link the dependencies
target_link_libraries(SCD4XPlus

    PUBLIC
        tl::expected
    PRIVATE
        sensirion_scd4x_driver
)

#  specify the public header file directory
#    PUBLIC means that any target linking to SCD4XPlus will also get this header file path
target_include_directories(SCD4XPlus PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# -------------------- build the examples (optional) --------------------

# if you want to build the examples, you can uncomment the following line
option(SCD4XPLUS_BUILD_EXAMPLES "Build examples for SCD4XPlus." OFF)
if(SCD4XPLUS_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

# -------------------- build the tests (optional) --------------------

# project-local test switch
option(SCD4XPLUS_BUILD_TESTS "Build tests for SCD4XPlus." OFF)
if(SCD4XPLUS_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()