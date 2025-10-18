// file: scd4x_error.hpp
#pragma once

#include <cstdint>
#include <string_view>

enum class Scd4xError : int16_t {
    NoError = 0,          

    // I2C/protocol layer errors see: embedded-i2c-scd4x/src/scd4x_hal.h
    CrcError = 1,         // CRC_ERROR
    I2cBusError = 2,      // I2C_BUS_ERROR
    I2cNack = 3,          // I2C_NACK_ERROR
    ByteNumError = 4,     // BYTE_NUM_ERROR

    // other errors
    NotImplemented = 31,  

    UnknownError = 99     
};

// map C layer int16_t error code to Scd4xError, fallback to UnknownError if unknown
inline Scd4xError mapToScd4xError(int16_t code) {
    switch (static_cast<Scd4xError>(code)) {
        case Scd4xError::NoError:
        case Scd4xError::CrcError:
        case Scd4xError::I2cBusError:
        case Scd4xError::I2cNack:
        case Scd4xError::ByteNumError:
        case Scd4xError::NotImplemented:
        case Scd4xError::UnknownError:
            return static_cast<Scd4xError>(code);
        default:
            return Scd4xError::UnknownError;
    }
}

// convert Scd4xError to string
inline std::string_view SCD4XerrorCodeToString(Scd4xError error) {
    switch (error) {
        case Scd4xError::NoError:
            return "No error.";
        case Scd4xError::CrcError:
            return "Protocol Error: CRC check failed.";
        case Scd4xError::I2cBusError:
            return "I2C Error: Bus error (arbitration lost/line fault).";
        case Scd4xError::I2cNack:
            return "I2C Error: NACK from device. Check wiring/address/state.";
        case Scd4xError::ByteNumError:
            return "Protocol Error: Invalid byte count (must be multiple of 2).";
        case Scd4xError::NotImplemented:
            return "HAL Error: Functionality not implemented.";
        case Scd4xError::UnknownError:
        default:
            return "An unknown error occurred.";
    }
}