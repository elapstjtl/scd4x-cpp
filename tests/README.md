# SCD4X++ Testing Documentation

This document describes the test coverage of the SCD4X++ library.

## Test Framework

- **Test Framework**: GoogleTest (gtest) + GoogleMock (gmock)
- **Testing Method**: Unit tests using Mock objects to simulate hardware
- **Number of Test Files**: 2 main test files

## How to Run Tests

### 1. Pull Submodules (including googletest)
```bash
git submodule update --init --recursive
```

### 2. Configure Build (enable library tests)
```bash
cmake -B build -DSCD4XPLUS_BUILD_TESTS=ON
```

### 3. Compile
```bash
cmake --build build
```

### 4. Run Tests
```bash
# Using CTest (recommended)
ctest --test-dir build --verbose

# Or run test executables directly
build/tests/test_core_functionality
build/tests/test_error_handling
```

---

## ✅ Tested Features

### Core Functionality Tests (`test_core_functionality.cpp`)

#### Basic Measurement Functions
| Function | Test Case | Description |
|----------|-----------|-------------|
| Object Construction | `Construction` | Test SCD4XPlus object creation |
| Start Periodic Measurement | `StartPeriodicMeasurement` | Test `start_periodic_measurement()` |
| Start Low Power Measurement | `StartLowPowerPeriodicMeasurement` | Test `start_low_power_periodic_measurement()` |
| Stop Measurement | `StopPeriodicMeasurement` | Test `stop_periodic_measurement()` |
| Data Ready Status (Not Ready) | `GetDataReadyStatus_NotReady` | Test data not ready scenario |
| Data Ready Status (Ready) | `GetDataReadyStatus_Ready` | Test data ready scenario |
| Read Measurement Data | `ReadMeasurement` | Test CO2, temperature, humidity reading |
| Complete Measurement Workflow | `MeasurementWorkflow` | Test start→check→read→stop workflow |

#### Sensor Information
| Function | Test Case | Description |
|----------|-----------|-------------|
| Read Serial Number | `GetSerialNumber` | Test `get_serial_number()` |

#### Basic Configuration Functions
| Function | Test Case | Description |
|----------|-----------|-------------|
| Set Temperature Offset (Raw) | `SetTemperatureOffsetRaw` | Test `set_temperature_offset_raw()` |
| Get Temperature Offset (Raw) | `GetTemperatureOffsetRaw` | Test `get_temperature_offset_raw()` |
| Set Temperature Offset (Celsius) | `SetTemperatureOffsetCelsius` | Test `set_temperature_offset_celsius()` |
| Get Temperature Offset (Celsius) | `GetTemperatureOffsetCelsius` | Test `get_temperature_offset_celsius()` |

**Number of Test Cases**: 13

---

### Error Handling Tests (`test_error_handling.cpp`)

#### I2C Communication Errors
| Function | Test Case | Description |
|----------|-----------|-------------|
| Start Measurement Write Failure | `StartMeasurement_I2cWriteFailure` | Test I2C write failure handling |
| Data Ready Read Failure | `GetDataReadyStatus_I2cReadFailure` | Test I2C read failure handling |
| Measurement Data Read Failure | `ReadMeasurement_I2cReadFailure` | Test I2C failure during data reading |
| Serial Number Read Failure | `GetSerialNumber_I2cFailure` | Test serial number read failure |
| Temperature Offset Write Failure | `SetTemperatureOffset_I2cWriteFailure` | Test configuration write failure |
| Temperature Offset Read Failure | `GetTemperatureOffset_I2cReadFailure` | Test configuration read failure |

#### CRC Validation Errors
| Function | Test Case | Description |
|----------|-----------|-------------|
| Data Ready Status CRC Error | `GetDataReadyStatus_CrcError` | Test CRC validation failure detection |
| Measurement Data CRC Error | `ReadMeasurement_CrcError` | Test data CRC error handling |

#### Other Error Scenarios
| Function | Test Case | Description |
|----------|-----------|-------------|
| Error Message Conversion | `ErrorMessageConversion` | Test error code to string conversion |
| Multiple Consecutive Failures | `MultipleConsecutiveFailures` | Test robustness against consecutive operation failures |

**Number of Test Cases**: 10

---

## ❌ Untested Features

The following features have not yet been implemented with tests:

### Advanced Configuration Functions
- ❌ `set_sensor_altitude()` / `get_sensor_altitude()` - Sensor altitude configuration
- ❌ `set_ambient_pressure()` / `get_ambient_pressure()` - Ambient pressure configuration (Pa)
- ❌ `set_ambient_pressure_raw()` / `get_ambient_pressure_raw()` - Ambient pressure configuration (hPa)

### Automatic Self-Calibration (ASC) Functions
- ❌ `set_automatic_self_calibration_enabled()` - Enable/disable ASC
- ❌ `get_automatic_self_calibration_enabled()` - Read ASC status
- ❌ `set_automatic_self_calibration_target()` - Set ASC target concentration
- ❌ `get_automatic_self_calibration_target()` - Read ASC target concentration
- ❌ `set_automatic_self_calibration_initial_period()` - Set ASC initial period (SCD41)
- ❌ `get_automatic_self_calibration_initial_period()` - Read ASC initial period (SCD41)
- ❌ `set_automatic_self_calibration_standard_period()` - Set ASC standard period (SCD41)
- ❌ `get_automatic_self_calibration_standard_period()` - Read ASC standard period (SCD41)

### Calibration Functions
- ❌ `perform_forced_recalibration()` - Force recalibration
- ❌ `perform_self_test()` - Self-test function

### EEPROM Operations
- ❌ `persist_settings()` - Persist settings to EEPROM
- ❌ `perform_factory_reset()` - Factory reset
- ❌ `reinit()` - Reinitialize

### Sensor Information
- ❌ `get_sensor_variant()` - Get sensor variant (SCD40/41/42/43)

### Power Management (SCD41 specific)
- ❌ `wake_up()` - Wake up from sleep mode
- ❌ `power_down()` - Enter sleep mode
- ❌ `measure_single_shot()` - Single shot measurement
- ❌ `measure_single_shot_and_read()` - Single shot measurement and read

## Limitations

1. **No Hardware Integration Tests**: All tests are unit tests based on Mock objects, without real hardware testing.
2. **Missing Timing Tests**: Sensor operation timing requirements (such as measurement intervals, delays, etc.) are not tested.
3. **Incomplete State Machine Tests**: Sensor state transitions (idle→measurement→sleep, etc.) are not comprehensively tested.

---

## Contributing Tests

If you want to extend test coverage, you can refer to the structure of existing test files:

1. Create new test files in the `tests/` directory (e.g., `test_calibration.cpp`)
2. Use the same Mock objects (`Mock_I2C` and `Mock_Delay`)
3. Add new test executables in `tests/CMakeLists.txt`
4. Update the test coverage statistics in this document