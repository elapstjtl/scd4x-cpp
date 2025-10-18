#pragma once

#include <gmock/gmock.h>
#include "SCD4XPlus/i2c_interface.hpp"

/**
 * @brief Mock implementation of I2C_Interface for testing
 * 
 * This class uses Google Mock to simulate I2C bus operations.
 * It allows testing without real hardware.
 */
class Mock_I2C : public I2C_Interface {
public:
    MOCK_METHOD(bool, write, (uint8_t device_address, const uint8_t* data, size_t len), (override));
    MOCK_METHOD(bool, read, (uint8_t device_address, uint8_t* data, size_t len), (override));
};

