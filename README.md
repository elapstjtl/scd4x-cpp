# SCD4x++ [![中文文档](https://img.shields.io/badge/中文文档-README_zh.md-blue.svg)](docs/README_zh.md)

[![License: BSD 3-Clause](https://img.shields.io/badge/License-BSD%203--Clause-blue.svg)](https://opensource.org/licenses/BSD-3-Clause)
[![C++17](https://img.shields.io/badge/C%2B%2B-17-blue.svg)](https://en.cppreference.com/w/cpp/17)
[![CMake](https://img.shields.io/badge/CMake-3.16%2B-green.svg)](https://cmake.org/)

Modern C++ library for Sensirion SCD4x series CO2 sensors (SCD40/41/42/43). Provides type-safe, platform-independent interfaces with complete sensor functionality support.

Based on the official SCD4x C library: [embedded-i2c-scd4x](https://github.com/Sensirion/embedded-i2c-scd4x.git)

## ✨ Features
- 🚀 **Modern C++17 Design** - Uses `std::string_view`, `[[nodiscard]]` and other modern features
- 🔧 **Platform Independent** - Supports any platform through dependency injection (Linux, STM32, Arduino, etc.)
- 🧪 **Gtest Testing** - 23 unit tests using GoogleTest + GoogleMock
- 📊 **Complete Functionality** - Supports all SCD4x official C library sensor functions (measurement, calibration, configuration, etc.)

## 🚀 Quick Start

### Dependencies

- **C++17 Compiler** (Required)
- CMake 3.16+
- Git (for submodules)

### Build Steps

**Please set up cross-compilation environment or build on Raspberry Pi before building.**

```bash
# 1. Clone project and initialize submodules
git clone https://github.com/elapstjtl/scd4x-cpp.git
cd SCD4x++
git submodule update --init --recursive

# 2. Configure build
cmake -B build -DSCD4XPLUS_BUILD_EXAMPLES=ON

# 3. Compile
cmake --build build

# 4. Run example (Raspberry Pi)
sudo ./build/examples/raspberry-pi/SCD4XPlus_example_raspberry_pi
```

### Using in Your Project

```cmake
# CMakeLists.txt
add_subdirectory(path/to/SCD4x++)
target_link_libraries(your_target SCD4XPlus)
```

## 📖 API Usage Examples

For detailed API usage examples, please refer to: [examples/raspberry-pi/main.cpp](examples/raspberry-pi/main.cpp)

This example demonstrates:
- Platform-specific hardware implementation (Linux I2C)
- Sensor initialization and configuration
- Periodic measurement and data processing
- Error handling mechanisms

## 🧪 Testing

The project includes unit tests:

```bash
# Build tests
cmake -B build -DSCD4XPLUS_BUILD_TESTS=ON
cmake --build build

# Run tests
ctest --test-dir build --verbose
```

### Test Coverage

- ✅ **Core Functionality** (13 tests) - Measurement, configuration, serial number reading
- ✅ **Error Handling** (10 tests) - I2C errors, CRC validation, exception cases
- 📋 **To Be Enhanced** - Advanced configuration, calibration functions, EEPROM operations

For detailed testing documentation, please refer to [tests/README.md](tests/README.md)

## 🌍 Supported Platforms

### Implemented
- **Linux** - Raspberry Pi (I2C + POSIX delay)

### Porting Guide

To support new platforms, you only need to implement two interfaces:

```cpp
// 1. Implement I2C interface
class YourPlatformI2C : public I2C_Interface {
    // Implement write() and read() methods
};

// 2. Implement delay interface
class YourPlatformDelay : public Delay_Interface {
    // Implement sleep_microseconds() method
};
```

## 📚 API Reference

### Core Measurement Functions

| Function | Description |
|----------|-------------|
| `start_periodic_measurement()` | Start periodic measurement (~5 second interval) |
| `start_low_power_periodic_measurement()` | Start low power measurement (~30 second interval) |
| `get_data_ready_status()` | Check if data is ready |
| `read_measurement()` | Read measurement data |
| `stop_periodic_measurement()` | Stop measurement |

### Configuration Functions

| Function | Description |
|----------|-------------|
| `set_temperature_offset_celsius()` | Set temperature offset |
| `set_sensor_altitude()` | Set sensor altitude |
| `set_ambient_pressure()` | Set ambient pressure |
| `set_automatic_self_calibration_enabled()` | Enable/disable automatic self-calibration |

### Calibration Functions

| Function | Description |
|----------|-------------|
| `perform_forced_recalibration()` | Perform forced recalibration |
| `perform_self_test()` | Perform self-test |

## 🤝 Contributing

Contributions are welcome! Please follow these requirements:

- Follow modern C++ best practices
- Add unit tests for new features
- Update relevant documentation
- Ensure all tests pass

## 📄 License

This project is licensed under the BSD 3-Clause License - see the [LICENSE](LICENSE) file for details.

## 🙏 Acknowledgments

- [Sensirion](https://www.sensirion.com/) - Official SCD4x sensor C driver
- [tl::expected](https://github.com/TartanLlama/expected) - Modern C++ error handling
- [GoogleTest](https://github.com/google/googletest) - Unit testing framework

## 📞 Support

- 🐛 **Bug Reports**: [Issues](https://github.com/elapstjtl/scd4x-cpp/issues)
- 💡 **Feature Requests**: [Discussions](https://github.com/elapstjtl/scd4x-cpp/discussions)
- 📧 **Contact**: [elapstjtl1@163.com](mailto:elapstjtl1@163.com)

---

**⭐ If this project helps you, please give it a star!**
