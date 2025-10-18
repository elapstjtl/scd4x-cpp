#include "SCD4XPlus/i2c_interface.hpp"
#include "SCD4XPlus/delay_interface.hpp"

// ================= global pointers: the connection point between C and C++ =================
// these static global pointers will save the specific hardware implementation objects provided by the user at runtime
static I2C_Interface* g_i2c_bus_ptr = nullptr;
static Delay_Interface* g_delay_ptr = nullptr;
// =================================================================


// ================= bridge of C++ side: register function =================
namespace SCD4XPlus_HAL_Bridge {
    // this function is called by the constructor of SCD4XPlus, to "activate" the bridge
    void register_interfaces(I2C_Interface& i2c_bus, Delay_Interface& delay) {
        g_i2c_bus_ptr = &i2c_bus;
        g_delay_ptr = &delay;
    }
}
// =================================================================


// ================= bridge of C side: implement C functions ===================
extern "C" {
    // include the official header file, to ensure our function signature is exactly the same as the official one
    #include "sensirion_i2c_hal.h"

    // implement all HAL functions required by the official library

    // in our design, the I2C bus is determined at the time of object creation, so this function does nothing
    // just return 0 (success) to let the C library continue
    int16_t sensirion_i2c_hal_select_bus(uint8_t bus_idx) {
        (void)bus_idx; // avoid "unused parameter" warning
        return 0;
    }

    // in our design, the I2C bus is determined at the time of object creation, so this function does nothing
    // just return 0 (success) to let the C library continue
    void sensirion_i2c_hal_init(void) {
        // do nothing
    }

    // in our design, the I2C bus is determined at the time of object creation, so this function does nothing
    // just return 0 (success) to let the C library continue
    void sensirion_i2c_hal_free(void) {
        // do nothing
    }

    // this is the key read operation bridge function
    int8_t sensirion_i2c_hal_read(uint8_t address, uint8_t* data, uint8_t count) {
        // check if the pointer is registered, then call the read method of the C++ object
        if (g_i2c_bus_ptr && g_i2c_bus_ptr->read(address, data, count)) {
            return 0; // success
        }
        // Map HAL read failure to I2C bus error code (2) so upper layers can translate to Scd4xError::I2cBusError
        return 2;
    }

    // this is the key write operation bridge function
    int8_t sensirion_i2c_hal_write(uint8_t address, const uint8_t* data, uint8_t count) {
        // check if the pointer is registered, then call the write method of the C++ object
        if (g_i2c_bus_ptr && g_i2c_bus_ptr->write(address, data, count)) {
            return 0;
        }
        // Map HAL write failure to I2C bus error code (2)
        return 2;
    }
    
    // this is the key delay bridge function
    void sensirion_i2c_hal_sleep_usec(uint32_t useconds) {
        if (g_delay_ptr) {
            g_delay_ptr->sleep_microseconds(useconds);
        }
    }
}
// =================================================================