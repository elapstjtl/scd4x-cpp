/**
 * @file test_error_handling.cpp
 * @brief Error handling tests for SCD4XPlus library
 * 
 * This file tests various error scenarios:
 * - I2C communication failures
 * - CRC errors
 * - Invalid responses
 */

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <cstring>
#include "SCD4XPlus/SCD4XPlus.hpp"
#include "SCD4XPlus/SCD4XPlus_error.hpp"
#include "mock_i2c.hpp"
#include "mock_delay.hpp"

using ::testing::_;
using ::testing::Return;
using ::testing::SetArrayArgument;
using ::testing::DoAll;

/**
 * @brief Test fixture for error handling tests
 */
class SCD4XPlusErrorTest : public ::testing::Test {
protected:
    Mock_I2C mock_i2c;
    Mock_Delay mock_delay;
    
    void SetUp() override {
        // Allow any delay calls
        EXPECT_CALL(mock_delay, sleep_microseconds(_))
            .Times(testing::AnyNumber());
    }
};

/**
 * @brief Test I2C write failure during start measurement
 */
TEST_F(SCD4XPlusErrorTest, StartMeasurement_I2cWriteFailure) {
    // Setup: initialization succeeds, but start command fails
    EXPECT_CALL(mock_i2c, write(0x62, _, _))
        .WillOnce(Return(true))   // Init succeeds
        .WillOnce(Return(false));  // Start command fails
    
    SCD4XPlus sensor(mock_i2c, mock_delay);
    
    // Act: try to start measurement
    auto result = sensor.start_periodic_measurement();
    
    // Assert: should return I2C error
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), Scd4xError::I2cBusError);
}

/**
 * @brief Test I2C read failure during get data ready status
 */
TEST_F(SCD4XPlusErrorTest, GetDataReadyStatus_I2cReadFailure) {
    // Setup: write succeeds, but read fails
    EXPECT_CALL(mock_i2c, write(0x62, _, _))
        .WillRepeatedly(Return(true));
    
    EXPECT_CALL(mock_i2c, read(0x62, _, 3))
        .WillOnce(Return(false));  // Read fails
    
    SCD4XPlus sensor(mock_i2c, mock_delay);
    
    // Act: try to get data ready status
    auto result = sensor.get_data_ready_status();
    
    // Assert: should return I2C error
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), Scd4xError::I2cBusError);
}

/**
 * @brief Test I2C read failure during read measurement
 */
TEST_F(SCD4XPlusErrorTest, ReadMeasurement_I2cReadFailure) {
    // Setup: write succeeds, but read fails
    EXPECT_CALL(mock_i2c, write(0x62, _, _))
        .WillRepeatedly(Return(true));
    
    EXPECT_CALL(mock_i2c, read(0x62, _, 9))
        .WillOnce(Return(false));  // Read fails
    
    SCD4XPlus sensor(mock_i2c, mock_delay);
    
    // Act: try to read measurement
    auto result = sensor.read_measurement();
    
    // Assert: should return I2C error
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), Scd4xError::I2cBusError);
}

/**
 * @brief Test CRC error during data ready status check
 */
TEST_F(SCD4XPlusErrorTest, GetDataReadyStatus_CrcError) {
    // Setup expectations
    EXPECT_CALL(mock_i2c, write(0x62, _, _))
        .WillRepeatedly(Return(true));
    
    // Mock data with intentionally wrong CRC
    EXPECT_CALL(mock_i2c, read(0x62, _, 3))
        .WillOnce(DoAll(
            testing::Invoke([](uint8_t, uint8_t* buf, size_t len) {
                const uint8_t data[3] = {0x00, 0x00, 0xFF};
                std::memcpy(buf, data, std::min<size_t>(len, sizeof(data)));
                return true;
            })
        ));
    
    SCD4XPlus sensor(mock_i2c, mock_delay);
    
    // Act: check data ready status
    auto result = sensor.get_data_ready_status();
    
    // Assert: should return CRC error
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), Scd4xError::CrcError);
}

/**
 * @brief Test CRC error during read measurement
 */
TEST_F(SCD4XPlusErrorTest, ReadMeasurement_CrcError) {
    // Setup expectations
    EXPECT_CALL(mock_i2c, write(0x62, _, _))
        .WillRepeatedly(Return(true));
    
    // Mock measurement data with wrong CRC
    EXPECT_CALL(mock_i2c, read(0x62, _, 9))
        .WillOnce(DoAll(
            testing::Invoke([](uint8_t, uint8_t* buf, size_t len) {
                const uint8_t data[9] = {
                    0x01, 0x90, 0xFF,
                    0x61, 0xA8, 0x60,
                    0xC3, 0x50, 0x3B
                };
                std::memcpy(buf, data, std::min<size_t>(len, sizeof(data)));
                return true;
            })
        ));
    
    SCD4XPlus sensor(mock_i2c, mock_delay);
    
    // Act: read measurement
    auto result = sensor.read_measurement();
    
    // Assert: should return CRC error
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), Scd4xError::CrcError);
}

/**
 * @brief Test I2C failure during serial number read
 */
TEST_F(SCD4XPlusErrorTest, GetSerialNumber_I2cFailure) {
    // Setup: write succeeds, but read fails
    EXPECT_CALL(mock_i2c, write(0x62, _, _))
        .WillRepeatedly(Return(true));
    
    EXPECT_CALL(mock_i2c, read(0x62, _, 9))
        .WillOnce(Return(false));
    
    SCD4XPlus sensor(mock_i2c, mock_delay);
    
    // Act: try to get serial number
    auto result = sensor.get_serial_number();
    
    // Assert: should return error
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), Scd4xError::I2cBusError);
}

/**
 * @brief Test I2C failure during temperature offset write
 */
TEST_F(SCD4XPlusErrorTest, SetTemperatureOffset_I2cWriteFailure) {
    // Setup: initialization succeeds, but set command fails
    EXPECT_CALL(mock_i2c, write(0x62, _, _))
        .WillOnce(Return(true))   // Init succeeds
        .WillOnce(Return(false));  // Set command fails
    
    SCD4XPlus sensor(mock_i2c, mock_delay);
    
    // Act: try to set temperature offset
    auto result = sensor.set_temperature_offset_raw(1500);
    
    // Assert: should return I2C error
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), Scd4xError::I2cBusError);
}

/**
 * @brief Test I2C failure during temperature offset read
 */
TEST_F(SCD4XPlusErrorTest, GetTemperatureOffset_I2cReadFailure) {
    // Setup: write succeeds, but read fails
    EXPECT_CALL(mock_i2c, write(0x62, _, _))
        .WillRepeatedly(Return(true));
    
    EXPECT_CALL(mock_i2c, read(0x62, _, 3))
        .WillOnce(Return(false));
    
    SCD4XPlus sensor(mock_i2c, mock_delay);
    
    // Act: try to get temperature offset
    auto result = sensor.get_temperature_offset_raw();
    
    // Assert: should return I2C error
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), Scd4xError::I2cBusError);
}

/**
 * @brief Test error message conversion for all error types
 */
TEST_F(SCD4XPlusErrorTest, ErrorMessageConversion) {
    // Test all error codes have proper string representations
    EXPECT_NE(SCD4XerrorCodeToString(Scd4xError::NoError), "");
    EXPECT_NE(SCD4XerrorCodeToString(Scd4xError::CrcError), "");
    EXPECT_NE(SCD4XerrorCodeToString(Scd4xError::I2cBusError), "");
    EXPECT_NE(SCD4XerrorCodeToString(Scd4xError::I2cNack), "");
    EXPECT_NE(SCD4XerrorCodeToString(Scd4xError::ByteNumError), "");
    EXPECT_NE(SCD4XerrorCodeToString(Scd4xError::NotImplemented), "");
    EXPECT_NE(SCD4XerrorCodeToString(Scd4xError::UnknownError), "");
    
    // Verify error messages contain expected keywords
    EXPECT_NE(std::string(SCD4XerrorCodeToString(Scd4xError::CrcError)).find("CRC"), std::string::npos);
    EXPECT_NE(std::string(SCD4XerrorCodeToString(Scd4xError::I2cBusError)).find("I2C"), std::string::npos);
    EXPECT_NE(std::string(SCD4XerrorCodeToString(Scd4xError::I2cNack)).find("NACK"), std::string::npos);
}

/**
 * @brief Test multiple consecutive failures
 */
TEST_F(SCD4XPlusErrorTest, MultipleConsecutiveFailures) {
    // Setup: initialization succeeds, subsequent operations fail
    EXPECT_CALL(mock_i2c, write(0x62, _, _))
        .WillOnce(Return(true))    // Init
        .WillOnce(Return(false))   // 1st operation fails
        .WillOnce(Return(false))   // 2nd operation fails
        .WillOnce(Return(false));  // 3rd operation fails
    
    SCD4XPlus sensor(mock_i2c, mock_delay);
    
    // Try multiple operations - all should fail
    auto result1 = sensor.start_periodic_measurement();
    ASSERT_FALSE(result1.has_value());
    
    auto result2 = sensor.start_low_power_periodic_measurement();
    ASSERT_FALSE(result2.has_value());
    
    auto result3 = sensor.set_temperature_offset_raw(1500);
    ASSERT_FALSE(result3.has_value());
}

// Run all tests
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}