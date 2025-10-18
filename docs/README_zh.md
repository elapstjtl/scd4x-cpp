# SCD4x++

[![License: BSD 3-Clause](https://img.shields.io/badge/License-BSD%203--Clause-blue.svg)](https://opensource.org/licenses/BSD-3-Clause)
[![C++17](https://img.shields.io/badge/C%2B%2B-17-blue.svg)](https://en.cppreference.com/w/cpp/17)
[![CMake](https://img.shields.io/badge/CMake-3.16%2B-green.svg)](https://cmake.org/)

现代C++库，用于Sensirion SCD4x系列CO2传感器（SCD40/41/42/43）。提供类型安全、平台无关的接口，支持完整的传感器功能。

基于SCD4x官方C库：[embedded-i2c-scd4x](https://github.com/Sensirion/embedded-i2c-scd4x.git)

## ✨ 特性
- 🚀 **现代C++17设计** - 使用`std::string_view`、`[[nodiscard]]`等现代特性
- 🔧 **平台无关** - 通过依赖注入支持任意平台（Linux、STM32、Arduino等）
- 🧪 **Gtest测试** - 23个单元测试，使用GoogleTest + GoogleMock
- 📊 **完整功能** - 支持所有SCD4x官方c库的传感器功能（测量、校准、配置等）

## 🚀 快速开始

### 依赖要求

- **C++17 编译器** (必需)
- CMake 3.16+
- Git（用于子模块）

### 构建步骤

**在构建前请先搭建交叉编译环境或者在树莓派上构建。**

```bash
# 1. 克隆项目并初始化子模块
git clone https://github.com/elapstjtl/scd4x-cpp.git
cd SCD4x++
git submodule update --init --recursive

# 2. 配置构建
cmake -B build -DSCD4XPLUS_BUILD_EXAMPLES=ON

# 3. 编译
cmake --build build

# 4. 运行示例（Raspberry Pi）
sudo ./build/examples/raspberry-pi/SCD4XPlus_example_raspberry_pi
```

### 在你的项目中使用

```cmake
# CMakeLists.txt
add_subdirectory(path/to/SCD4x++)
target_link_libraries(your_target SCD4XPlus)
```

## 📖 API 使用示例

详细的API使用示例请参考：[examples/raspberry-pi/main.cpp](examples/raspberry-pi/main.cpp)

该示例展示了：
- 平台特定的硬件实现（Linux I2C）
- 传感器初始化和配置
- 周期性测量和数据处理
- 错误处理机制

## 🧪 测试

项目包含单元测试：

```bash
# 构建测试
cmake -B build -DSCD4XPLUS_BUILD_TESTS=ON
cmake --build build

# 运行测试
ctest --test-dir build --verbose
```

### 测试覆盖

- ✅ **核心功能** (13个测试) - 测量、配置、序列号读取
- ✅ **错误处理** (10个测试) - I2C错误、CRC验证、异常情况
- 📋 **待完善** - 高级配置、校准功能、EEPROM操作

详细测试文档请参考 [tests/README.md](tests/README.md)

## 🌍 支持的平台

### 已实现
- **Linux** - Raspberry Pi (I2C + POSIX延时)

### 移植指南

要支持新平台，只需实现两个接口：

```cpp
// 1. 实现I2C接口
class YourPlatformI2C : public I2C_Interface {
    // 实现write()和read()方法
};

// 2. 实现延时接口
class YourPlatformDelay : public Delay_Interface {
    // 实现sleep_microseconds()方法
};
```

## 📚 API 参考

### 核心测量功能

| 函数 | 描述 |
|------|------|
| `start_periodic_measurement()` | 启动周期性测量（~5秒间隔） |
| `start_low_power_periodic_measurement()` | 启动低功耗测量（~30秒间隔） |
| `get_data_ready_status()` | 检查数据是否就绪 |
| `read_measurement()` | 读取测量数据 |
| `stop_periodic_measurement()` | 停止测量 |

### 配置功能

| 函数 | 描述 |
|------|------|
| `set_temperature_offset_celsius()` | 设置温度偏移 |
| `set_sensor_altitude()` | 设置传感器海拔 |
| `set_ambient_pressure()` | 设置环境气压 |
| `set_automatic_self_calibration_enabled()` | 启用/禁用自动自校准 |

### 校准功能

| 函数 | 描述 |
|------|------|
| `perform_forced_recalibration()` | 执行强制校准 |
| `perform_self_test()` | 执行自检 |

## 🤝 贡献

欢迎贡献代码！请遵循以下要求：

- 遵循现代C++最佳实践
- 为新功能添加单元测试
- 更新相关文档
- 确保所有测试通过

## 📄 许可证

本项目采用 BSD 3-Clause 许可证 - 查看 [LICENSE](LICENSE) 文件了解详情。

## 🙏 致谢

- [Sensirion](https://www.sensirion.com/) - SCD4x传感器官方c驱动
- [tl::expected](https://github.com/TartanLlama/expected) - 现代C++错误处理
- [GoogleTest](https://github.com/google/googletest) - 单元测试框架

## 📞 支持

- 🐛 **Bug报告**: [Issues](https://github.com/elapstjtl/scd4x-cpp/issues)
- 💡 **功能请求**: [Discussions](https://github.com/elapstjtl/scd4x-cpp/discussions)
- 📧 **联系**: [elapstjtl1@163.com](mailto:elapstjtl1@163.com)

---

**⭐ 如果这个项目对你有帮助，请给它一个星标！**


