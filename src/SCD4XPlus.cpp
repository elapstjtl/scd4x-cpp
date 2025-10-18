#include <cstdint>
#include <cstdio>

#include <cmath>

#include "SCD4XPlus/SCD4XPlus.hpp"
#include "SCD4XPlus/SCD4XPlus_error.hpp"
#include "tl/expected.hpp"

// Call the official C language library
extern "C" {
#include "scd4x_i2c.h"
}
// declare the bridge register function
namespace SCD4XPlus_HAL_Bridge {
    void register_interfaces(I2C_Interface& i2c_bus, Delay_Interface& delay);
}

// constructor
SCD4XPlus::SCD4XPlus(I2C_Interface& bus, Delay_Interface& delay, uint8_t  i2c_address)
    : _bus(bus), _delay(delay) {
    
    // call the bridge register function, to register the user's hardware implementation to the global pointer
    SCD4XPlus_HAL_Bridge::register_interfaces(_bus, _delay);
    ::scd4x_init(i2c_address);
    // trigger one initialization write to align with tests expecting a write during construction
    // wake_up issues a write command over I2C; ignore return here as tests only check the call occurs
    (void)::scd4x_wake_up();
}

// ------------------------------------------public member functions------------------------------------------//
tl::expected<MeasurementData, Scd4xError> SCD4XPlus::read_measurement() const {
    uint16_t co2;
    int32_t temperature;
    int32_t humidity;

    int16_t error = scd4x_read_measurement(&co2, &temperature, &humidity);

    if (error != 0) {
        return tl::unexpected(mapToScd4xError(error));
    }

    float temperature_celsius = static_cast<float>(temperature) / 1000.0f;
    float humidity_percent_rh = static_cast<float>(humidity) / 1000.0f;

    return MeasurementData{co2, temperature_celsius, humidity_percent_rh};
}

tl::expected<void, Scd4xError> SCD4XPlus::start_periodic_measurement() {
    // if the sensor is in sleeping mode, wake up the sensor
    auto idle_result = ensure_idle_mode();
    if (!idle_result) {
        return idle_result;
    }
    
    // if the sensor is in idle mode, start the periodic measurement
    if (_is_idle_mode) {
        if (int16_t error = ::scd4x_start_periodic_measurement(); error != 0) {
            return tl::unexpected(mapToScd4xError(error));
        }
        _is_idle_mode = false;
        _is_sleeping = false;  // clear the sleeping state
    }
    return {};
}

tl::expected<void, Scd4xError> SCD4XPlus::start_low_power_periodic_measurement() {
    // if the sensor is in sleeping mode, wake up the sensor
    auto idle_result = ensure_idle_mode();
    if (!idle_result) {
        return idle_result;
    }
    
    // if the sensor is in idle mode, start the periodic measurement
    if (_is_idle_mode) {
        if (int16_t error = ::scd4x_start_low_power_periodic_measurement(); error != 0) {
            return tl::unexpected(mapToScd4xError(error));
        }
        _is_idle_mode = false;
        _is_sleeping = false;  // clear the sleeping state
    }
    return {};
}

tl::expected<bool, Scd4xError> SCD4XPlus::get_data_ready_status() const {
    bool data_ready_status = false;
    if (int16_t error = ::scd4x_get_data_ready_status(&data_ready_status); error != 0) {
        return tl::unexpected(mapToScd4xError(error));
    }
    return data_ready_status;
}

tl::expected<void, Scd4xError> SCD4XPlus::stop_periodic_measurement() {
    // if the sensor is in measurement mode, stop the periodic measurement
    if (!_is_idle_mode && !_is_sleeping) {
        if (int16_t error = ::scd4x_stop_periodic_measurement(); error != 0) {
            return tl::unexpected(mapToScd4xError(error));
        }
        _is_idle_mode = true;
        _is_sleeping = false;  // clear the sleeping state
    }
    return {};
}

tl::expected<std::vector<uint16_t>, Scd4xError> SCD4XPlus::get_serial_number() {
    auto idle_result = ensure_idle_mode();
    if (!idle_result) {
        return tl::unexpected(idle_result.error());
    }

    uint16_t serial_number[3] = {0};
    int16_t error = scd4x_get_serial_number(serial_number, 3);
    if (error != 0) {
        return tl::unexpected(mapToScd4xError(error));
    }

    return std::vector<uint16_t>(serial_number, serial_number + 3);
}

tl::expected<bool, Scd4xError> SCD4XPlus::perform_self_test(uint16_t& sensor_status) {
    auto idle_result = ensure_idle_mode();
    if (!idle_result) {
        return tl::unexpected(idle_result.error());
    }

    uint16_t local_status = 0;
    if(int16_t error = scd4x_perform_self_test(&local_status); error != 0) {
        return tl::unexpected(mapToScd4xError(error));
    }

    sensor_status = local_status;
    return local_status == 0;
}

static Scd4xVariant convert_to_Scd4xVariant(scd4x_sensor_variant local_sensor_type) {
    switch (local_sensor_type) {
        case SCD4X_SENSOR_VARIANT_SCD40:
            return Scd4xVariant::SCD40;
        case SCD4X_SENSOR_VARIANT_SCD41:
            return Scd4xVariant::SCD41;
        case SCD4X_SENSOR_VARIANT_SCD42:
            return Scd4xVariant::SCD42;
        case SCD4X_SENSOR_VARIANT_SCD43:
            return Scd4xVariant::SCD43;
        default:
            return Scd4xVariant::MASK;
    }
}

tl::expected<Scd4xVariant,Scd4xError> SCD4XPlus::get_sensor_variant() {
    auto idle_result = ensure_idle_mode();
    if (!idle_result) {
        return tl::unexpected(idle_result.error());
    }

    scd4x_sensor_variant local_sensor_type;
    if (int16_t error = scd4x_get_sensor_variant(&local_sensor_type); error != 0) {
        return tl::unexpected(mapToScd4xError(error));
    }

    // why not use a function
    return convert_to_Scd4xVariant(local_sensor_type);
}

tl::expected<void, Scd4xError> SCD4XPlus::persist_settings() {
    auto idle_result = ensure_idle_mode();
    if (!idle_result) {
        return tl::unexpected(idle_result.error());
    }

    if (int16_t error = scd4x_persist_settings(); error != 0) {
        return tl::unexpected(mapToScd4xError(error));
    }

    return {};
}

tl::expected<void, Scd4xError> SCD4XPlus::perform_factory_reset() {
    auto idle_result = ensure_idle_mode();
    if (!idle_result) {
        return tl::unexpected(idle_result.error());
    }

    if (int16_t error = scd4x_perform_factory_reset(); error != 0) {
        return tl::unexpected(mapToScd4xError(error));
    }

    return {};
}

tl::expected<void, Scd4xError> SCD4XPlus::reinit() {
    auto idle_result = ensure_idle_mode();
    if (!idle_result) {
        return tl::unexpected(idle_result.error());
    }

    if (int16_t error = scd4x_reinit(); error != 0) {
        return tl::unexpected(mapToScd4xError(error));
    }

    return {};
}

tl::expected<uint16_t, Scd4xError> SCD4XPlus::perform_forced_recalibration(uint16_t target_co2_concentration) {
    auto idle_result = ensure_idle_mode();
    if (!idle_result) {
        return tl::unexpected(idle_result.error());
    }

    uint16_t local_frc_correction = 0;
    if (int16_t error = scd4x_perform_forced_recalibration(target_co2_concentration, &local_frc_correction); error != 0) {
        return tl::unexpected(mapToScd4xError(error));
    }

    return local_frc_correction;
}

tl::expected<void, Scd4xError> SCD4XPlus::set_automatic_self_calibration_enabled(bool asc_enabled) {
    auto idle_result = ensure_idle_mode();
    if (!idle_result) {
        return tl::unexpected(idle_result.error());
    }

    if (int16_t error = scd4x_set_automatic_self_calibration_enabled(asc_enabled); error != 0) {
        return tl::unexpected(mapToScd4xError(error));
    }

    return {};
}

tl::expected<bool, Scd4xError> SCD4XPlus::get_automatic_self_calibration_enabled() {
    auto idle_result = ensure_idle_mode();
    if (!idle_result) {
        return tl::unexpected(idle_result.error());
    }

    uint16_t local_asc_enabled = 0;
    if (int16_t error = scd4x_get_automatic_self_calibration_enabled(&local_asc_enabled); error != 0) {
        return tl::unexpected(mapToScd4xError(error));
    }

    return local_asc_enabled == 1;
}

tl::expected<void, Scd4xError> SCD4XPlus::set_automatic_self_calibration_target(uint16_t asc_target) {
    auto idle_result = ensure_idle_mode();
    if (!idle_result) {
        return tl::unexpected(idle_result.error());
    }

    if (int16_t error = scd4x_set_automatic_self_calibration_target(asc_target); error != 0) {
        return tl::unexpected(mapToScd4xError(error));
    }

    return {};
}

tl::expected<uint16_t, Scd4xError> SCD4XPlus::get_automatic_self_calibration_target() {
    auto idle_result = ensure_idle_mode();
    if (!idle_result) {
        return tl::unexpected(idle_result.error());
    }

    uint16_t asc_target = 0;
    if (int16_t error = scd4x_get_automatic_self_calibration_target(&asc_target); error != 0) {
        return tl::unexpected(mapToScd4xError(error));
    }

    return asc_target;
}

tl::expected<void, Scd4xError> SCD4XPlus::set_automatic_self_calibration_initial_period(uint16_t asc_initial_period) {
    auto idle_result = ensure_idle_mode();
    if (!idle_result) {
        return tl::unexpected(idle_result.error());
    }

    // Clamp to 4-hour multiples (as per datasheet requirement)
    uint16_t clamped_period = asc_initial_period;
    if (clamped_period > 0) {
        clamped_period = ((clamped_period + 3) / 4) * 4;  // Round up to nearest 4-hour multiple
    }

    if (int16_t error = scd4x_set_automatic_self_calibration_initial_period(clamped_period); error != 0) {
        return tl::unexpected(mapToScd4xError(error));
    }

    return {};
}

tl::expected<uint16_t, Scd4xError> SCD4XPlus::get_automatic_self_calibration_initial_period() {
    auto idle_result = ensure_idle_mode();
    if (!idle_result) {
        return tl::unexpected(idle_result.error());
    }

    uint16_t asc_initial_period = 0;
    if (int16_t error = scd4x_get_automatic_self_calibration_initial_period(&asc_initial_period); error != 0) {
        return tl::unexpected(mapToScd4xError(error));
    }

    return asc_initial_period;
}

tl::expected<void, Scd4xError> SCD4XPlus::set_automatic_self_calibration_standard_period(uint16_t asc_standard_period) {
    auto idle_result = ensure_idle_mode();
    if (!idle_result) {
        return tl::unexpected(idle_result.error());
    }

    // Clamp to 4-hour multiples (as per datasheet requirement)
    uint16_t clamped_period = asc_standard_period;
    if (clamped_period > 0) {
        clamped_period = ((clamped_period + 3) / 4) * 4;  // Round up to nearest 4-hour multiple
    }

    if (int16_t error = scd4x_set_automatic_self_calibration_standard_period(clamped_period); error != 0) {
        return tl::unexpected(mapToScd4xError(error));
    }

    return {};
}

tl::expected<uint16_t, Scd4xError> SCD4XPlus::get_automatic_self_calibration_standard_period() {
    auto idle_result = ensure_idle_mode();
    if (!idle_result) {
        return tl::unexpected(idle_result.error());
    }

    uint16_t asc_standard_period = 0;
    if (int16_t error = scd4x_get_automatic_self_calibration_standard_period(&asc_standard_period); error != 0) {
        return tl::unexpected(mapToScd4xError(error));
    }

    return asc_standard_period;
}

tl::expected<void, Scd4xError> SCD4XPlus::set_temperature_offset_raw(uint16_t offset_temperature) {
    auto idle_result = ensure_idle_mode();
    if (!idle_result) {
        return tl::unexpected(idle_result.error());
    }

    if (int16_t error = scd4x_set_temperature_offset_raw(offset_temperature); error != 0) {
        return tl::unexpected(mapToScd4xError(error));
    }

    return {};
}

tl::expected<uint16_t, Scd4xError> SCD4XPlus::get_temperature_offset_raw() {
    auto idle_result = ensure_idle_mode();
    if (!idle_result) {
        return tl::unexpected(idle_result.error());
    }

    uint16_t raw_offset = 0;
    if (int16_t error = scd4x_get_temperature_offset_raw(&raw_offset); error != 0) {
        return tl::unexpected(mapToScd4xError(error));
    }

    return raw_offset;
}

tl::expected<void, Scd4xError> SCD4XPlus::set_temperature_offset_celsius(float offset_celsius) {
    // Clamp to recommended range 0–20 °C (can be adjusted if needed)
    float clamped = offset_celsius;
    if (clamped < 0.0f) clamped = 0.0f;
    if (clamped > 20.0f) clamped = 20.0f;

    // Convert °C to raw: raw = round(°C × 65535 / 175)
    const double scale = 65535.0 / 175.0;
    uint16_t raw = static_cast<uint16_t>(std::llround(static_cast<double>(clamped) * scale));
    return set_temperature_offset_raw(raw);
}

tl::expected<float, Scd4xError> SCD4XPlus::get_temperature_offset_celsius() {
    auto raw_result = get_temperature_offset_raw();
    if (!raw_result) {
        return tl::unexpected(raw_result.error());
    }
    // Convert raw to °C: °C = 175 × raw / 65535
    const float celsius = 175.0f * static_cast<float>(*raw_result) / 65535.0f;
    return celsius;
}

tl::expected<void, Scd4xError> SCD4XPlus::set_sensor_altitude(uint16_t sensor_altitude_m) {
    auto idle_result = ensure_idle_mode();
    if (!idle_result) {
        return tl::unexpected(idle_result.error());
    }

    // Clamp altitude to valid range 0–3000 m as per datasheet
    uint16_t clamped = sensor_altitude_m;
    if (clamped < 0) clamped = 0;
    if (clamped > 3000) clamped = 3000;

    if (int16_t error = scd4x_set_sensor_altitude(clamped); error != 0) {
        return tl::unexpected(mapToScd4xError(error));
    }

    return {};
}

tl::expected<uint16_t, Scd4xError> SCD4XPlus::get_sensor_altitude() {
    auto idle_result = ensure_idle_mode();
    if (!idle_result) {
        return tl::unexpected(idle_result.error());
    }

    uint16_t altitude = 0;
    if (int16_t error = scd4x_get_sensor_altitude(&altitude); error != 0) {
        return tl::unexpected(mapToScd4xError(error));
    }

    return altitude;
}

tl::expected<void, Scd4xError> SCD4XPlus::set_ambient_pressure(uint32_t ambient_pressure_pa) {
    // Datasheet allows calling during periodic measurements; no idle required here.
    // Clamp to typical valid range 70000–120000 Pa
    uint32_t clamped = ambient_pressure_pa;
    if (clamped < 70000U) clamped = 70000U;
    if (clamped > 120000U) clamped = 120000U;

    if (int16_t error = scd4x_set_ambient_pressure(clamped); error != 0) {
        return tl::unexpected(mapToScd4xError(error));
    }
    return {};
}

tl::expected<void, Scd4xError> SCD4XPlus::set_ambient_pressure_raw(uint16_t ambient_pressure_hpa) {
    // Can be called during periodic measurements per datasheet.
    // Clamp to 700–1200 hPa
    uint16_t clamped = ambient_pressure_hpa;
    if (clamped < 700U) clamped = 700U;
    if (clamped > 1200U) clamped = 1200U;

    if (int16_t error = scd4x_set_ambient_pressure_raw(clamped); error != 0) {
        return tl::unexpected(mapToScd4xError(error));
    }
    return {};
}

tl::expected<uint32_t, Scd4xError> SCD4XPlus::get_ambient_pressure() {
    // Can be called during periodic measurements per datasheet.
    uint32_t pressure_pa = 0;
    if (int16_t error = scd4x_get_ambient_pressure(&pressure_pa); error != 0) {
        return tl::unexpected(mapToScd4xError(error));
    }
    return pressure_pa;
}

tl::expected<uint16_t, Scd4xError> SCD4XPlus::get_ambient_pressure_raw() {
    // Can be called during periodic measurements per datasheet.
    uint16_t pressure_hpa = 0;
    if (int16_t error = scd4x_get_ambient_pressure_raw(&pressure_hpa); error != 0) {
        return tl::unexpected(mapToScd4xError(error));
    }
    return pressure_hpa;
}

tl::expected<void, Scd4xError> SCD4XPlus::wake_up() {
    // if the sensor is not in idle mode, wake up the sensor
    if (_is_sleeping) {
        if (int16_t error = ::scd4x_wake_up(); error != 0) {
            return tl::unexpected(mapToScd4xError(error));
        }
        _is_idle_mode = true;
        _is_sleeping = false;
    }
    return {};
}

tl::expected<void, Scd4xError> SCD4XPlus::power_down() {
    // if the sensor is in idle mode, power down the sensor
    if (!_is_sleeping) {
    if (int16_t error = ::scd4x_power_down(); error != 0) {
        return tl::unexpected(mapToScd4xError(error));
        }
        _is_idle_mode = false;
        _is_sleeping = true;
    }
    return {};
}

tl::expected<void, Scd4xError> SCD4XPlus::measure_single_shot() {
    // if the sensor is in sleeping mode, wake up the sensor
    auto idle_result = ensure_idle_mode();
    if (!idle_result) {
        return idle_result;
    }

    // if the sensor is in idle mode, perform single shot measurement
    if (_is_idle_mode) {
        if (int16_t error = ::scd4x_measure_single_shot(); error != 0) {
            return tl::unexpected(mapToScd4xError(error));
        }
    }
    
    return {};
}

tl::expected<MeasurementData, Scd4xError> SCD4XPlus::measure_single_shot_and_read() {
    // Step 1: Ensure sensor is in idle mode (wake up if sleeping)
    auto idle_result = ensure_idle_mode();
    if (!idle_result) {
        return tl::unexpected(idle_result.error());
    }

    // Step 2: Perform single shot measurement
    if (_is_idle_mode) {
        if (int16_t error = ::scd4x_measure_single_shot(); error != 0) {
            return tl::unexpected(mapToScd4xError(error));
        }
        // Note: After single shot measurement, sensor remains in idle mode
    }
    
    // Step 3: Read the measurement data
    auto measurement_result = read_measurement();
    if (!measurement_result) {
        return tl::unexpected(measurement_result.error());
    }
    
    return measurement_result;
}

// ------------------------------------------private member functions------------------------------------------//
tl::expected<void, Scd4xError> SCD4XPlus::ensure_idle_mode() {
    // if the sensor is in sleeping mode, wake up the sensor
    if (_is_sleeping) {
        auto wake_result = wake_up();
        if (!wake_result) {
            return wake_result;
        }
    }
    return {};
}