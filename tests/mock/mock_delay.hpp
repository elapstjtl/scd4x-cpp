#pragma once

#include <gmock/gmock.h>
#include "SCD4XPlus/delay_interface.hpp"

/**
 * @brief Mock implementation of Delay_Interface for testing
 * 
 * This class uses Google Mock to simulate delay operations.
 * It allows testing without actual time delays.
 */
class Mock_Delay : public Delay_Interface {
public:
    MOCK_METHOD(void, sleep_microseconds, (uint32_t usec), (override));
};

