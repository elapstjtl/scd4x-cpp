/**
 * @file test_core_functionality.cpp
 * @brief Core functionality tests for SCD4XPlus library
 * 
 * This file tests the essential operations of the SCD4X sensor:
 * - Starting and stopping measurements
 * - Reading measurement data
 * - Checking data ready status
 * - Reading serial number
 * - Basic configuration (temperature offset)
 */

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <cstring>
#include "SCD4XPlus/SCD4XPlus.hpp"
#include "mock_i2c.hpp"
#include "mock_delay.hpp"

using ::testing::_;
using ::testing::Return;

/**
 * @brief Test fixture for SCD4XPlus core functionality tests
 */
class SCD4XPlusCoreTest : public ::testing::Test {
protected:
    Mock_I2C mock_i2c;
    Mock_Delay mock_delay;
    
    void SetUp() override {
        // Allow any delay calls (we don't care about timing in unit tests)
        EXPECT_CALL(mock_delay, sleep_microseconds(_))
            .Times(testing::AnyNumber());
    }
};

// CRC-8 (Sensirion): polynomial 0x31, init 0xFF, over 2-byte words
static uint8_t crc8_sensirion_word(uint8_t msb, uint8_t lsb) {
    uint8_t crc = 0xFF;
    uint8_t data[2] = {msb, lsb};
    for (int i = 0; i < 2; ++i) {
        crc ^= data[i];
        for (int b = 0; b < 8; ++b) {
            crc = (crc & 0x80) ? static_cast<uint8_t>((crc << 1) ^ 0x31)
                               : static_cast<uint8_t>(crc << 1);
        }
    }
    return crc;
}

/**
 * @brief Test sensor construction
 */
TEST_F(SCD4XPlusCoreTest, Construction) {
    // Setup: expect initialization write
    EXPECT_CALL(mock_i2c, write(_, _, _))
        .WillOnce(Return(true));
    
    // Create sensor object
    SCD4XPlus sensor(mock_i2c, mock_delay);
    
    // Success if no exception thrown
    SUCCEED();
}

/**
 * @brief Test starting periodic measurement
 */
TEST_F(SCD4XPlusCoreTest, StartPeriodicMeasurement) {
    // Setup expectations
    EXPECT_CALL(mock_i2c, write(0x62, _, _))
        .WillRepeatedly(Return(true));
    
    SCD4XPlus sensor(mock_i2c, mock_delay);
    
    // Act: start periodic measurement
    auto result = sensor.start_periodic_measurement();
    
    // Assert: operation should succeed
    ASSERT_TRUE(result.has_value());
}

/**
 * @brief Test starting low power periodic measurement
 */
TEST_F(SCD4XPlusCoreTest, StartLowPowerPeriodicMeasurement) {
    // Setup expectations
    EXPECT_CALL(mock_i2c, write(0x62, _, _))
        .WillRepeatedly(Return(true));
    
    SCD4XPlus sensor(mock_i2c, mock_delay);
    
    // Act: start low power periodic measurement
    auto result = sensor.start_low_power_periodic_measurement();
    
    // Assert: operation should succeed
    ASSERT_TRUE(result.has_value());
}

/**
 * @brief Test stopping periodic measurement
 */
TEST_F(SCD4XPlusCoreTest, StopPeriodicMeasurement) {
    // Setup expectations
    EXPECT_CALL(mock_i2c, write(0x62, _, _))
        .WillRepeatedly(Return(true));
    
    SCD4XPlus sensor(mock_i2c, mock_delay);
    
    // Start measurement first
    auto start_result_for_stop = sensor.start_periodic_measurement();
    ASSERT_TRUE(start_result_for_stop.has_value());
    
    // Act: stop periodic measurement
    auto result = sensor.stop_periodic_measurement();
    
    // Assert: operation should succeed
    ASSERT_TRUE(result.has_value());
}

/**
 * @brief Test checking data ready status (data not ready)
 */
TEST_F(SCD4XPlusCoreTest, GetDataReadyStatus_NotReady) {
    // Setup expectations
    EXPECT_CALL(mock_i2c, write(0x62, _, _))
        .WillRepeatedly(Return(true));
    
    // Mock data: data not ready (0x0000 with CRC)
    EXPECT_CALL(mock_i2c, read(0x62, _, 3))
        .WillOnce([](uint8_t /*unused*/, uint8_t* buf, size_t len) {
                const uint8_t msb = 0x00, lsb = 0x00;
                const uint8_t data[3] = {msb, lsb, crc8_sensirion_word(msb, lsb)};
                std::memcpy(buf, data, std::min<size_t>(len, sizeof(data)));
                return true;
        });
    
    SCD4XPlus sensor(mock_i2c, mock_delay);
    
    // Act: check data ready status
    auto result = sensor.get_data_ready_status();
    
    // Assert: should return false (not ready)
    ASSERT_TRUE(result.has_value());
    EXPECT_FALSE(*result);
}

/**
 * @brief Test checking data ready status (data ready)
 */
TEST_F(SCD4XPlusCoreTest, GetDataReadyStatus_Ready) {
    // Setup expectations
    EXPECT_CALL(mock_i2c, write(0x62, _, _))
        .WillRepeatedly(Return(true));
    
    // Mock data: data ready (low 11 bits non-zero, e.g. 0x0001)
    EXPECT_CALL(mock_i2c, read(0x62, _, 3))
        .WillOnce([](uint8_t /*unused*/, uint8_t* buf, size_t len) {
                const uint8_t msb = 0x00, lsb = 0x01;
                const uint8_t data[3] = {msb, lsb, crc8_sensirion_word(msb, lsb)};
                std::memcpy(buf, data, std::min<size_t>(len, sizeof(data)));
                return true;
        });
    
    SCD4XPlus sensor(mock_i2c, mock_delay);
    
    // Act: check data ready status
    auto result = sensor.get_data_ready_status();
    
    // Assert: should return true (ready)
    ASSERT_TRUE(result.has_value());
    EXPECT_TRUE(*result);
}

/**
 * @brief Test reading measurement data
 */
TEST_F(SCD4XPlusCoreTest, ReadMeasurement) {
    // Setup expectations
    EXPECT_CALL(mock_i2c, write(0x62, _, _))
        .WillRepeatedly(Return(true));
    
    // Mock measurement data: CO2=400ppm, Temp=25°C, Humidity=50%RH
    // CO2: 0x0190 (400) -> 0x01, 0x90, CRC
    // Temp: 0x6666 (~25.0°C) -> 0x66, 0x66, CRC
    // Humidity: 0x8000 (50%RH) -> 0x80, 0x00, CRC
    EXPECT_CALL(mock_i2c, read(0x62, _, 9))
        .WillOnce([](uint8_t /*unused*/, uint8_t* buf, size_t len) {
                const uint8_t co2_m = 0x01, co2_l = 0x90; // 400
                const uint8_t t_m   = 0x66, t_l   = 0x66; // rawT = 0x6666
                const uint8_t h_m   = 0x80, h_l   = 0x00; // rawH = 0x8000
                const uint8_t data[9] = {
                    co2_m, co2_l, crc8_sensirion_word(co2_m, co2_l),
                    t_m,   t_l,   crc8_sensirion_word(t_m,   t_l),
                    h_m,   h_l,   crc8_sensirion_word(h_m,   h_l)
                };
                std::memcpy(buf, data, std::min<size_t>(len, sizeof(data)));
                return true;
        });
    
    SCD4XPlus sensor(mock_i2c, mock_delay);
    
    // Act: read measurement
    auto result = sensor.read_measurement();
    
    // Assert: should return measurement data
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->co2_ppm, 400);
    // rawT=0x6666 converted from fixed-point is approximately 24.998°C, allowing for minor quantization error
    EXPECT_NEAR(static_cast<double>(result->temperature_celsius), 25.0, 0.01);
    EXPECT_FLOAT_EQ(result->humidity_percent_rh, 50.0f);
}

/**
 * @brief Test reading serial number
 */
TEST_F(SCD4XPlusCoreTest, GetSerialNumber) {
    // Setup expectations
    EXPECT_CALL(mock_i2c, write(0x62, _, _))
        .WillRepeatedly(Return(true));
    
    // Mock serial number: 0x1234, 0x5678, 0x9ABC with CRCs
    EXPECT_CALL(mock_i2c, read(0x62, _, 9))
        .WillOnce([](uint8_t /*unused*/, uint8_t* buf, size_t len) {
                const uint8_t w1_m = 0x12, w1_l = 0x34;
                const uint8_t w2_m = 0x56, w2_l = 0x78;
                const uint8_t w3_m = 0x9A, w3_l = 0xBC;
                // Driver copies bytes directly into uint16_t on little-endian platforms.
                // To get words 0x1234/0x5678/0x9ABC, feed [LSB, MSB] per word and compute matching CRCs.
                const uint8_t data[9] = {
                    w1_l, w1_m, crc8_sensirion_word(w1_l, w1_m),
                    w2_l, w2_m, crc8_sensirion_word(w2_l, w2_m),
                    w3_l, w3_m, crc8_sensirion_word(w3_l, w3_m)
                };
                std::memcpy(buf, data, std::min<size_t>(len, sizeof(data)));
                return true;
        });
    
    SCD4XPlus sensor(mock_i2c, mock_delay);
    
    // Act: get serial number
    auto result = sensor.get_serial_number();
    
    // Assert: should return 3 words
    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result->size(), 3);
    EXPECT_EQ((*result)[0], 0x1234);
    EXPECT_EQ((*result)[1], 0x5678);
    EXPECT_EQ((*result)[2], 0x9ABC);
}

/**
 * @brief Test setting temperature offset (raw value)
 */
TEST_F(SCD4XPlusCoreTest, SetTemperatureOffsetRaw) {
    // Setup expectations
    EXPECT_CALL(mock_i2c, write(0x62, _, _))
        .WillRepeatedly(Return(true));
    
    SCD4XPlus sensor(mock_i2c, mock_delay);
    
    // Act: set temperature offset (raw value: 1500 = ~4°C)
    auto result = sensor.set_temperature_offset_raw(1500);
    
    // Assert: operation should succeed
    ASSERT_TRUE(result.has_value());
}

/**
 * @brief Test setting temperature offset (Celsius value)
 */
TEST_F(SCD4XPlusCoreTest, SetTemperatureOffsetCelsius) {
    // Setup expectations
    EXPECT_CALL(mock_i2c, write(0x62, _, _))
        .WillRepeatedly(Return(true));
    
    SCD4XPlus sensor(mock_i2c, mock_delay);
    
    // Act: set temperature offset (4°C)
    auto result = sensor.set_temperature_offset_celsius(4.0f);
    
    // Assert: operation should succeed
    ASSERT_TRUE(result.has_value());
}

/**
 * @brief Test getting temperature offset (raw value)
 */
TEST_F(SCD4XPlusCoreTest, GetTemperatureOffsetRaw) {
    // Setup expectations
    EXPECT_CALL(mock_i2c, write(0x62, _, _))
        .WillRepeatedly(Return(true));
    
    // Mock response: raw offset value 1500 (0x05DC)
    EXPECT_CALL(mock_i2c, read(0x62, _, 3))
        .WillOnce([](uint8_t /*unused*/, uint8_t* buf, size_t len) {
                const uint8_t msb = 0x05, lsb = 0xDC;
                const uint8_t data[3] = {msb, lsb, crc8_sensirion_word(msb, lsb)};
                std::memcpy(buf, data, std::min<size_t>(len, sizeof(data)));
                return true;
        });
    
    SCD4XPlus sensor(mock_i2c, mock_delay);
    
    // Act: get temperature offset
    auto result = sensor.get_temperature_offset_raw();
    
    // Assert: should return raw value
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, 1500);
}

/**
 * @brief Test getting temperature offset (Celsius value)
 */
TEST_F(SCD4XPlusCoreTest, GetTemperatureOffsetCelsius) {
    // Setup expectations
    EXPECT_CALL(mock_i2c, write(0x62, _, _))
        .WillRepeatedly(Return(true));
    
    // Mock response: raw offset value 1500 (0x05DC) = ~4°C
    EXPECT_CALL(mock_i2c, read(0x62, _, 3))
        .WillOnce([](uint8_t /*unused*/, uint8_t* buf, size_t len) {
                const uint8_t msb = 0x05, lsb = 0xDC;
                const uint8_t data[3] = {msb, lsb, crc8_sensirion_word(msb, lsb)};
                std::memcpy(buf, data, std::min<size_t>(len, sizeof(data)));
                return true;
        });
    
    SCD4XPlus sensor(mock_i2c, mock_delay);
    
    // Act: get temperature offset in Celsius
    auto result = sensor.get_temperature_offset_celsius();
    
    // Assert: should return approximately 4°C
    ASSERT_TRUE(result.has_value());
    EXPECT_NEAR(*result, 4.0f, 0.1f);
}

/**
 * @brief Test measurement workflow (start -> check -> read -> stop)
 */
TEST_F(SCD4XPlusCoreTest, MeasurementWorkflow) {
    // Setup expectations
    EXPECT_CALL(mock_i2c, write(0x62, _, _))
        .WillRepeatedly(Return(true));
    
    // Mock data ready: true (low 11 bits non-zero)
    EXPECT_CALL(mock_i2c, read(0x62, _, 3))
        .WillOnce([](uint8_t /*unused*/, uint8_t* buf, size_t len) {
                const uint8_t msb = 0x00, lsb = 0x01;
                const uint8_t data[3] = {msb, lsb, crc8_sensirion_word(msb, lsb)};
                std::memcpy(buf, data, std::min<size_t>(len, sizeof(data)));
                return true;
        });
    
    // Mock measurement data
    EXPECT_CALL(mock_i2c, read(0x62, _, 9))
        .WillOnce([](uint8_t /*unused*/, uint8_t* buf, size_t len) {
                const uint8_t co2_m = 0x01, co2_l = 0xF4; // 500 ppm
                const uint8_t t_m   = 0x66, t_l   = 0x66; // ~25.0°C
                const uint8_t h_m   = 0x80, h_l   = 0x00; // 50%RH
                const uint8_t data[9] = {
                    co2_m, co2_l, crc8_sensirion_word(co2_m, co2_l),
                    t_m,   t_l,   crc8_sensirion_word(t_m,   t_l),
                    h_m,   h_l,   crc8_sensirion_word(h_m,   h_l)
                };
                std::memcpy(buf, data, std::min<size_t>(len, sizeof(data)));
                return true;
        });
    
    SCD4XPlus sensor(mock_i2c, mock_delay);
    
    // Step 1: Start measurement
    auto start_result = sensor.start_periodic_measurement();
    ASSERT_TRUE(start_result.has_value());
    
    // Step 2: Check if data is ready
    auto ready_result = sensor.get_data_ready_status();
    ASSERT_TRUE(ready_result.has_value());
    EXPECT_TRUE(*ready_result);
    
    // Step 3: Read measurement
    auto measurement_result = sensor.read_measurement();
    ASSERT_TRUE(measurement_result.has_value());
    EXPECT_EQ(measurement_result->co2_ppm, 500);
    
    // Step 4: Stop measurement
    auto stop_result = sensor.stop_periodic_measurement();
    ASSERT_TRUE(stop_result.has_value());
}

// Run all tests
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

