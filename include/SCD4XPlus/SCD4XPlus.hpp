#pragma once
// In SCD4XPlus.hpp
#include <optional>
#include <cstdint>
#include <functional>
#include <string_view>

#include <tl/expected.hpp>

#include "SCD4XPlus/i2c_interface.hpp"
#include "SCD4XPlus/delay_interface.hpp"
#include "SCD4XPlus/SCD4XPlus_error.hpp"

// data structure
struct MeasurementData {
    uint16_t co2_ppm; // CO2 concentration in ppm
    float temperature_celsius; // temperature in Celsius
    float humidity_percent_rh; // humidity in percent RH
};

struct RawMeasurementData {
    uint16_t raw_co2_ppm; // CO2 concentration in ppm
    float raw_temperature_celsius; // temperature in Celsius
    float raw_humidity_percent_rh; // humidity in percent RH
};

enum class Scd4xVariant : uint16_t {
    SCD40  = 0x0000,
    SCD41  = 0x1000,
    SCD42  = 0x2000,
    SCD43  = 0x5000,
    MASK = 0xF000 
};
class SCD4XPlus {
    public:
        
        /**
         * @brief Construct a new SCD4XPlus object
         * 
         * @param bus I2C bus
         */
        explicit SCD4XPlus(I2C_Interface& bus, Delay_Interface& delay, uint8_t i2c_address = 0x62);
    
        // public member functions

        /**
         * @brief Start periodic measurement, Interval: about 5s
         * 
         * @note if the sensor is in sleeping mode, this function will wake up the sensor first.
         * 
         * @return tl::expected<void, Scd4xError> success return empty, failure return error code.
         */
        [[nodiscard]] tl::expected<void, Scd4xError> start_periodic_measurement();

        /**
        * @brief Start low power periodic measurement. Interval: about 30s
         * 
        * @note use get_data_ready_status to check if the data is ready to read,read_measurement to read the data,stop_periodic_measurement to stop the measurement.
         * 
        * @return tl::expected<void, Scd4xError> success return empty, failure return error code.
        */
        [[nodiscard]] tl::expected<void, Scd4xError> start_low_power_periodic_measurement();

        /**
         * @brief ask if measurement data ready to read
         * 
         * @return tl::expected<bool, Scd4xError> success return data ready status(bool), failure return error code.
         */
        [[nodiscard]] tl::expected<bool, Scd4xError> get_data_ready_status() const;

        /**
         * @brief Read the measurement data
         * 
         * @note use scd4x_get_data_ready_status before,avoid read empty data
         * 
         * @return tl::expected<MeasurementData, Scd4xError> success return measurement data(MeasurementData), failure return error code.
         */
        [[nodiscard]] tl::expected<MeasurementData, Scd4xError> read_measurement() const;

        /**
         * @brief Stop periodic measurement
         * 
         * @note if the sensor is in sleeping mode, this function will wake up the sensor first.
         * 
         * @return tl::expected<void, Scd4xError> success return empty, failure return error code.
         */
        [[nodiscard]] tl::expected<void, Scd4xError>stop_periodic_measurement();

        /**
        * @brief Read the sensor's unique serial number.
        *
        * Reading out the serial number can be used to check if the sensor is in idle mode.
        *
        * @note This command is only available in idle mode.
        *
        * @return tl::expected<std::vector<uint16_t>, Scd4xError> 
        * @return success return serial number(means chip is in idle mode), failure return error code.
        */
        [[nodiscard]] tl::expected<std::vector<uint16_t>, Scd4xError> get_serial_number();

        /**
        * @brief Perform self test to assess sensor functionality and power supply.
        *
        * Can be used as an end-of-line test to check the sensor functionality.
        *
        * @param[in] sensor_status If sensor status is equal to 0, no malfunction has been detected.
        * @param[out] bool If sensor Self-inspection passed,return 1.
        *
        * @note This command is only available in idle mode. this function will persistent 10s
        *
        * @return error_code 0 on success, an error code otherwise.
        */
        [[nodiscard]] tl::expected<bool, Scd4xError> perform_self_test(uint16_t& sensor_status);


        /**
        * @brief .Reads out the SCD4x sensor variant.

        * @note This command is only available in idle mode.
        *
        * @return Scd4xVariant enum type
        */
        [[nodiscard]] tl::expected<Scd4xVariant,Scd4xError> get_sensor_variant();

        /**
        * @brief .Writes all sensor settings into EEPROM.

        * @note This command is only available in idle mode.
        * @note !!!Attention EEPROM have a limited number of write cycles
        *
        * @return tl::expected<void, Scd4xError> success return empty, failure return error code.
        */
        [[nodiscard]] tl::expected<void, Scd4xError> persist_settings();

        /**
        * @brief Reset all sensor settings to factory defaults.
        *
        * Performs a factory reset to erase all configuration settings stored in the EEPROM
        * and clears the FRC (Forced Recalibration) and ASC (Automatic Self-Calibration) 
        * algorithm history. This operation restores the sensor to its original factory state.
        *
        * Settings that will be reset include:
        * - Temperature offset
        * - Sensor altitude
        * - Ambient pressure compensation
        * - ASC enabled/disabled state
        * - ASC target value and periods
        * - All calibration history data
        *
        * @warning This is an irreversible operation. All user configurations and 
        *          calibration data will be permanently lost.
        *
        * @note This command is only available in idle mode.
        *
        * @return tl::expected<void, Scd4xError> success return empty, failure return error code.
        */
        [[nodiscard]] tl::expected<void, Scd4xError> perform_factory_reset();


        /**
        * @brief Reinitialize the sensor by reloading settings from EEPROM.
        *
        * Reinitializes the sensor by reloading all user settings from EEPROM and applying
        * them to the current sensor state. This is a non-destructive operation that restores
        * the sensor to the configuration stored in EEPROM without losing any saved data.
        *
        * Settings that will be reloaded include:
        * - Temperature offset
        * - Sensor altitude
        * - Ambient pressure compensation
        * - ASC (Automatic Self-Calibration) configuration
        * - All other user-configured parameters
        *
        * This function is useful for:
        * - Recovering from temporary sensor state issues
        * - Applying configuration changes after EEPROM updates
        * - Soft reset without losing calibration data
        *
        * If the reinit command does not trigger the desired re-initialization,
        * a power-cycle should be applied to the sensor.
        *
        * @note This command is only available in idle mode.
        *
        * @return tl::expected<void, Scd4xError> success return empty, failure return error code.
        */
        [[nodiscard]] tl::expected<void, Scd4xError> reinit();

        /**
         * @brief Perform a forced recalibration (FRC) of the CO₂ concentration.
         *
         * This function performs a forced recalibration to adjust the sensor's CO₂ measurement
         * based on a known reference concentration. This is useful for maintaining accuracy when
         * the sensor's automatic self-calibration (ASC) is disabled or when precise calibration
         * is required in controlled environments.
         *
         * To successfully conduct an accurate FRC, the following steps must be carried out:
         *
         * 1. **Pre-operation Phase**: Operate the SCD4x in the operation mode later used for
         *    normal sensor operation (e.g., periodic measurement) for at least 3 minutes in
         *    an environment with a homogeneous and constant CO₂ concentration. The sensor must
         *    be operated at the voltage desired for the application when performing the FRC.
         *
         * 2. **Stop Measurement**: Issue the stop_periodic_measurement command to ensure the
         *    sensor is in idle mode.
         *
         * 3. **Execute FRC**: Call this function with the known CO₂ concentration value.
         *
         * **Important Notes:**
         * - This command is only available in idle mode
         * - The sensor must be operated for at least 3 minutes before FRC
         * - The environment must have stable, known CO₂ concentration
         * - FRC correction value is calculated as: frc_correction - 0x8000
         * - A return value of 0xFFFF indicates FRC failure (sensor not operated properly)
         *
         * **Typical Use Cases:**
         * - Calibration in controlled laboratory environments
         * - Maintenance of accuracy when ASC is disabled
         * - Initial sensor setup with known reference gas
         * - Periodic recalibration in industrial applications
         *
         * @param target_co2_concentration Target CO₂ concentration in ppm (400-2000 ppm recommended)
         *
         * @return tl::expected<uint16_t, Scd4xError> Success returns FRC correction value, failure returns error code
         *
         * @warning Ensure sensor is in idle mode and has been operated for at least 3 minutes
         * @warning FRC should only be performed in stable CO₂ environments
         */
        [[nodiscard]] tl::expected<uint16_t, Scd4xError> perform_forced_recalibration(uint16_t target_co2_concentration);


        /**
         * @brief Set the temperature compensation offset (raw value).
         *
         * Setting the temperature offset allows optimization of the reported
         * relative humidity and temperature based on the final device's
         * thermal characteristics (self-heating, airflow, mounting, etc.).
         *
         * Conversion between °C and raw value:
         * - raw = Toffset(°C) × 65535 / 175
         * - Recommended Toffset range: 0 °C to 20 °C
         * - Default factory Toffset: 4 °C
         *
         * Notes:
         * - This command is only available in idle mode.
         * - To persist this setting across power cycles, call persist_settings().
         * - EEPROM has limited write cycles.
         *
         * @param offset_temperature Temperature offset in raw units
         *        (see conversion above for °C → raw).
         *
         * @return tl::expected<void, Scd4xError> Success returns empty, failure returns error code.
         */
        [[nodiscard]] tl::expected<void, Scd4xError> set_temperature_offset_raw(uint16_t offset_temperature);

        /**
         * @brief Get the raw temperature compensation offset used by the sensor.
         *
         * Returns the current temperature offset in raw units. Convert to °C via:
         * - Toffset(°C) = 175 × raw / 65535
         *
         * Notes:
         * - This command is only available in idle mode.
         *
         * @return tl::expected<uint16_t, Scd4xError> Success returns raw offset value, failure returns error code.
         */
        [[nodiscard]] tl::expected<uint16_t, Scd4xError> get_temperature_offset_raw();

        /**
         * @brief Set the temperature compensation offset in degrees Celsius.
         *
         * Convenience wrapper around set_temperature_offset_raw().
         * Converts °C to raw using: raw = round(°C × 65535 / 175).
         * The input value may be clamped to a recommended range (e.g. 0–20 °C).
         *
         * @param offset_celsius Temperature offset in degrees Celsius.
         * @return tl::expected<void, Scd4xError> Success returns empty, failure returns error code.
         */
        [[nodiscard]] tl::expected<void, Scd4xError> set_temperature_offset_celsius(float offset_celsius);

        /**
         * @brief Get the temperature compensation offset in degrees Celsius.
         *
         * Convenience wrapper around get_temperature_offset_raw().
         * Converts raw to °C using: °C = 175 × raw / 65535.
         *
         * @return tl::expected<float, Scd4xError> Success returns °C value, failure returns error code.
         */
        [[nodiscard]] tl::expected<float, Scd4xError> get_temperature_offset_celsius();

        /**
         * @brief Set the sensor altitude in meters above sea level.
         *
         * Sets the altitude once after device installation. Valid range: 0–3000 m.
         * Overrides any previously set ambient pressure compensation.
         *
         * Notes:
         * - This command is only available in idle mode.
         * - To persist across power cycles, call persist_settings().
         *
         * @param sensor_altitude_m Altitude in meters (will be clamped to 0–3000).
         * @return tl::expected<void, Scd4xError> Success returns empty, failure returns error code.
         */
        [[nodiscard]] tl::expected<void, Scd4xError> set_sensor_altitude(uint16_t sensor_altitude_m);

        /**
         * @brief Get the sensor altitude in meters above sea level.
         *
         * Notes:
         * - This command is only available in idle mode.
         *
         * @return tl::expected<uint16_t, Scd4xError> Success returns altitude in meters, failure returns error code.
         */
        [[nodiscard]] tl::expected<uint16_t, Scd4xError> get_sensor_altitude();

        /**
         * @brief Set ambient pressure in Pascal (Pa).
         *
         * Convenience wrapper that accepts pressure in Pa and programs the sensor.
         * Valid range: 70000–120000 Pa (typical). This can be called during
         * periodic measurements to enable continuous pressure compensation.
         * Note: setting ambient pressure overrides compensation from sensor altitude.
         *
         * @param ambient_pressure_pa Ambient pressure in Pa.
         * @return tl::expected<void, Scd4xError> Success returns empty, failure returns error code.
         */
        [[nodiscard]] tl::expected<void, Scd4xError> set_ambient_pressure(uint32_t ambient_pressure_pa);

        /**
         * @brief Set ambient pressure in hectoPascal (hPa) raw units.
         *
         * Low-level wrapper corresponding to scd4x_set_ambient_pressure_raw().
         * Valid range: 700–1200 hPa. May be called during periodic measurement.
         *
         * @param ambient_pressure_hpa Ambient pressure in hPa.
         * @return tl::expected<void, Scd4xError> Success returns empty, failure returns error code.
         */
        [[nodiscard]] tl::expected<void, Scd4xError> set_ambient_pressure_raw(uint16_t ambient_pressure_hpa);

        /**
         * @brief Get ambient pressure in Pascal (Pa).
         *
         * Convenience wrapper that retrieves pressure in Pa units.
         * This can be called during periodic measurements to read the current
         * ambient pressure compensation value.
         *
         * @return tl::expected<uint32_t, Scd4xError> Success returns pressure in Pa, failure returns error code.
         */
        [[nodiscard]] tl::expected<uint32_t, Scd4xError> get_ambient_pressure();

        /**
         * @brief Get ambient pressure in hectoPascal (hPa) raw units.
         *
         * Low-level wrapper corresponding to scd4x_get_ambient_pressure_raw().
         * Returns the raw pressure value as programmed by the sensor.
         * This can be called during periodic measurements.
         *
         * @return tl::expected<uint16_t, Scd4xError> Success returns pressure in hPa, failure returns error code.
         */
        [[nodiscard]] tl::expected<uint16_t, Scd4xError> get_ambient_pressure_raw();


        /**
         * @brief Enable or disable automatic self calibration (ASC).
         *
         * This function sets the current state (enabled/disabled) of the ASC feature.
         * By default, ASC is enabled and provides excellent long-term stability of SCD4x
         * without the need for regular user intervention.
         *
         * **ASC Algorithm Overview:**
         * The ASC algorithm leverages the sensor's measurement history and assumes that
         * the sensor is exposed to a known minimum background CO₂ concentration at least
         * once over a period of cumulative operation.
         *
         * **Default ASC Behavior:**
         * By default, the ASC algorithm assumes that the sensor is exposed to outdoor
         * fresh air at 400 ppm CO₂ concentration at least once per week of accumulated
         * operation using one of the following measurement modes for at least 4 hours
         * without interruption at a time:
         * - Periodic measurement mode
         * - Low power periodic measurement mode
         * - Single shot mode with a measurement interval of 5 minutes (SCD41 only)
         *
         * **When to Enable ASC:**
         * - Most general applications
         * - Long-term unattended operation
         * - Environments with periodic exposure to fresh air
         * - Applications where manual calibration is not practical
         *
         * **When to Disable ASC:**
         * - Sensor always exposed to high CO₂ concentrations
         * - Controlled laboratory environments
         * - Applications requiring manual calibration control
         * - Environments where ASC assumptions are not met
         *
         * **Important Notes:**
         * - This command is only available in idle mode
         * - To save the setting to EEPROM, call persist_settings() after this function
         * - EEPROM has limited write cycles, use persist_settings() judiciously
         * - ASC settings are restored from EEPROM on sensor initialization
         *
         * @param asc_enabled ASC enable state: true enables ASC, false disables ASC
         *
         * @return tl::expected<void, Scd4xError> Success returns empty, failure returns error code
         *
         * @warning Ensure sensor is in idle mode before calling this function
         * @warning Call persist_settings() to save changes to EEPROM
         * @warning EEPROM has limited write cycles
         */
        [[nodiscard]] tl::expected<void, Scd4xError> set_automatic_self_calibration_enabled(bool asc_enabled);

        /**
         * @brief Check if automatic self calibration (ASC) is enabled.
         *
         * This function retrieves the current state of the ASC feature, indicating whether
         * automatic self calibration is currently enabled or disabled on the sensor.
         *
         * **ASC Status Values:**
         * - `1`: ASC is enabled - sensor will automatically calibrate based on exposure
         *        to background CO₂ concentrations
         * - `0`: ASC is disabled - sensor requires manual calibration (e.g., FRC)
         *
         * **Use Cases:**
         * - Verify current ASC configuration
         * - Debug calibration issues
         * - Implement conditional logic based on ASC state
         * - Monitor sensor configuration changes
         *
         * **Important Notes:**
         * - This command is only available in idle mode
         * - The returned value reflects the current RAM setting
         * - EEPROM settings are loaded on sensor initialization
         * - Use persist_settings() to save current settings to EEPROM
         *
         * @param asc_enabled Output parameter for ASC status: 1 if enabled, 0 if disabled
         *
         * @return tl::expected<bool, Scd4xError> Success returns ASC enable state, failure returns error code
         *
         * @warning Ensure sensor is in idle mode before calling this function
         *
         */
        [[nodiscard]] tl::expected<bool, Scd4xError> get_automatic_self_calibration_enabled();

        /**
         * @brief Set the automatic self calibration (ASC) target concentration.
         *
         * This function sets the target CO₂ concentration that the ASC algorithm
         * will use as a baseline for automatic calibration. The ASC algorithm
         * assumes that the sensor is periodically exposed to this target concentration
         * and uses it to maintain long-term accuracy.
         *
         * **Default ASC Target:**
         * The default ASC target is 400 ppm CO₂, which represents typical outdoor
         * fresh air concentration.
         *
         * **Typical Target Values:**
         * - 400 ppm: Standard outdoor air (default)
         * - 350-450 ppm: Typical outdoor range
         * - Custom values: Based on specific application requirements
         *
         * **Important Notes:**
         * - This command is only available in idle mode
         * - To save the setting to EEPROM, call persist_settings() after this function
         * - EEPROM has limited write cycles, use persist_settings() judiciously
         * - ASC target settings are restored from EEPROM on sensor initialization
         *
         * @param asc_target ASC baseline target concentration in ppm CO₂
         *
         * @return tl::expected<void, Scd4xError> Success returns empty, failure returns error code
         *
         * @warning Ensure sensor is in idle mode before calling this function
         * @warning Call persist_settings() to save changes to EEPROM
         * @warning EEPROM has limited write cycles
         */
        [[nodiscard]] tl::expected<void, Scd4xError> set_automatic_self_calibration_target(uint16_t asc_target);

        /**
         * @brief Get the automatic self calibration (ASC) target concentration.
         *
         * This function retrieves the current ASC target concentration that the
         * sensor uses for automatic calibration. This value represents the CO₂
         * concentration that the ASC algorithm assumes the sensor is periodically
         * exposed to.
         *
         * **Use Cases:**
         * - Verify current ASC target configuration
         * - Debug calibration issues
         * - Implement conditional logic based on ASC target
         * - Monitor sensor configuration changes
         *
         * **Important Notes:**
         * - This command is only available in idle mode
         * - The returned value reflects the current RAM setting
         * - EEPROM settings are loaded on sensor initialization
         * - Use persist_settings() to save current settings to EEPROM
         *
         * @return tl::expected<uint16_t, Scd4xError> Success returns ASC target in ppm CO₂, failure returns error code
         *
         * @warning Ensure sensor is in idle mode before calling this function
         */
        [[nodiscard]] tl::expected<uint16_t, Scd4xError> get_automatic_self_calibration_target();

        /**
         * @brief Set the automatic self calibration (ASC) initial period.
         *
         * This function sets the duration of the initial period for ASC correction.
         * During this initial period, the ASC algorithm performs more frequent
         * calibration adjustments to establish accurate baseline parameters.
         *
         * **Default ASC Initial Period:**
         * The default initial period is 44 hours, during which the sensor performs
         * more aggressive calibration to establish baseline parameters.
         *
         * **Allowed Values:**
         * - Must be integer multiples of 4 hours
         * - Typical range: 4-168 hours (1 day - 1 week)
         * - Value 0: Performs immediate correction (no initial period)
         *
         * **Single Shot Operation Note:**
         * For single shot measurements, this parameter assumes a 5-minute measurement
         * interval. If measurements are taken at different intervals, scale the
         * parameter accordingly (e.g., 10-minute intervals: multiply by 0.5).
         *
         * **Important Notes:**
         * - This command is only available for SCD41 sensors
         * - This command is only available in idle mode
         * - To save the setting to EEPROM, call persist_settings() after this function
         * - EEPROM has limited write cycles, use persist_settings() judiciously
         *
         * @param asc_initial_period ASC initial period in hours (must be multiple of 4)
         *
         * @return tl::expected<void, Scd4xError> Success returns empty, failure returns error code
         *
         * @warning Ensure sensor is in idle mode before calling this function
         * @warning Only available for SCD41 sensors
         * @warning Call persist_settings() to save changes to EEPROM
         */
        [[nodiscard]] tl::expected<void, Scd4xError> set_automatic_self_calibration_initial_period(uint16_t asc_initial_period);

        /**
         * @brief Get the automatic self calibration (ASC) initial period.
         *
         * This function retrieves the current ASC initial period setting.
         * This value represents how long the sensor spends in the aggressive
         * calibration phase before transitioning to the standard ASC period.
         *
         * **Use Cases:**
         * - Verify current ASC initial period configuration
         * - Debug calibration timing issues
         * - Monitor sensor configuration changes
         * - Optimize calibration parameters for specific applications
         *
         * **Important Notes:**
         * - This command is only available for SCD41 sensors
         * - This command is only available in idle mode
         * - The returned value reflects the current RAM setting
         * - EEPROM settings are loaded on sensor initialization
         *
         * @return tl::expected<uint16_t, Scd4xError> Success returns initial period in hours, failure returns error code
         *
         * @warning Ensure sensor is in idle mode before calling this function
         * @warning Only available for SCD41 sensors
         */
        [[nodiscard]] tl::expected<uint16_t, Scd4xError> get_automatic_self_calibration_initial_period();

        /**
         * @brief Set the automatic self calibration (ASC) standard period.
         *
         * This function sets the standard period for ASC correction, which occurs
         * after the initial aggressive calibration period. During this standard period,
         * the ASC algorithm performs less frequent but ongoing calibration adjustments
         * to maintain long-term accuracy.
         *
         * **Default ASC Standard Period:**
         * The default standard period is 156 hours (6.5 days), during which the sensor
         * performs regular calibration checks to maintain accuracy.
         *
         * **Allowed Values:**
         * - Must be integer multiples of 4 hours
         * - Typical range: 4-720 hours (1 day - 1 month)
         * - Value 0: Performs immediate correction (no standard period)
         *
         * **ASC Two-Phase Process:**
         * 1. **Initial Period**: More aggressive calibration (default: 44 hours)
         * 2. **Standard Period**: Regular maintenance calibration (default: 156 hours)
         *
         * **Single Shot Operation Note:**
         * For single shot measurements, this parameter assumes a 5-minute measurement
         * interval. If measurements are taken at different intervals, scale the
         * parameter accordingly (e.g., 10-minute intervals: multiply by 0.5).
         *
         * **Important Notes:**
         * - This command is only available for SCD41 sensors
         * - This command is only available in idle mode
         * - To save the setting to EEPROM, call persist_settings() after this function
         * - EEPROM has limited write cycles, use persist_settings() judiciously
         *
         * @param asc_standard_period ASC standard period in hours (must be multiple of 4)
         *
         * @return tl::expected<void, Scd4xError> Success returns empty, failure returns error code
         *
         * @warning Ensure sensor is in idle mode before calling this function
         * @warning Only available for SCD41 sensors
         * @warning Call persist_settings() to save changes to EEPROM
         */
        [[nodiscard]] tl::expected<void, Scd4xError> set_automatic_self_calibration_standard_period(uint16_t asc_standard_period);

        /**
         * @brief Get the automatic self calibration (ASC) standard period.
         *
         * This function retrieves the current ASC standard period setting.
         * This value represents the duration between regular calibration checks
         * during the standard maintenance phase of ASC operation.
         *
         * **Use Cases:**
         * - Verify current ASC standard period configuration
         * - Debug calibration timing issues
         * - Monitor sensor configuration changes
         * - Optimize calibration parameters for specific applications
         *
         * **Important Notes:**
         * - This command is only available for SCD41 sensors
         * - This command is only available in idle mode
         * - The returned value reflects the current RAM setting
         * - EEPROM settings are loaded on sensor initialization
         *
         * @return tl::expected<uint16_t, Scd4xError> Success returns standard period in hours, failure returns error code
         *
         * @warning Ensure sensor is in idle mode before calling this function
         * @warning Only available for SCD41 sensors
         */
        [[nodiscard]] tl::expected<uint16_t, Scd4xError> get_automatic_self_calibration_standard_period();

        /**
        * @brief Wake up sensor from sleep mode to idle mode.
        *
        * Wake up the sensor from sleep mode into idle mode. Note that the SCD4x does
        * not acknowledge the wake_up command. The sensor's idle state after wake up
        * can be verified by reading out the serial number.
        *
        * @note This command is only available for SCD41.
        *
        * @return tl::expected<void, Scd4xError> success return empty, failure return error code.
        */
        [[nodiscard]] tl::expected<void, Scd4xError> wake_up();

        /**
        * @brief Power down sensor to sleep mode.
        *
        * Power down the sensor.
        *
        * @note This command is only available for SCD41.
        *
        * @return tl::expected<void, Scd4xError> success return empty, failure return error code.
        */
        [[nodiscard]] tl::expected<void, Scd4xError> power_down();

        /**
        * @brief Read the sensor data single shot
        *
        * @note This command is only available for SCD41.
        * @note after call this function, use read_measurement() to read data
        *
        * @return tl::expected<void, Scd4xError> success return empty, failure return error code.
        */
        [[nodiscard]] tl::expected<void, Scd4xError> measure_single_shot();

        /**
        * @brief Perform a single shot measurement and read the results.
        *
        * This function performs a complete single shot measurement cycle:
        * 1. Ensures sensor is in idle mode (wakes up if sleeping)
        * 2. Performs single shot measurement
        * 3. Reads and returns the measurement data
        *
        * @note This command is only available for SCD41.
        * @note This is a convenience function that combines measure_single_shot() and read_measurement().
        *
        * @return tl::expected<MeasurementData, Scd4xError> success returns measurement data, error otherwise
        */
        [[nodiscard]] tl::expected<MeasurementData, Scd4xError> measure_single_shot_and_read();


    private:
        /**
         * @brief Ensure sensor is in idle mode before starting measurement
         * 
         * If the sensor is in sleeping mode, wake it up first.
         * 
         * @return tl::expected<void, Scd4xError> success if sensor is ready, error otherwise
         */
        [[nodiscard]] tl::expected<void, Scd4xError> ensure_idle_mode();

        // private member variables
        bool _is_idle_mode = true;  
        bool _is_sleeping = false;
        I2C_Interface& _bus;
        Delay_Interface& _delay;
    };
