#pragma once

#include "esphome/components/binary_sensor/binary_sensor.h"
#include "esphome/components/i2c/i2c.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/core/component.h"
#include "esphome/core/defines.h"
#include "esphome/core/helpers.h"

#ifdef USE_SWITCH
#include "esphome/components/switch/switch.h"
#endif

namespace esphome {
namespace axp2101 {

enum AXP2101Model {
  AXP2101_M5CORE2,
};

enum AXP2101Rail {
  AXP2101_RAIL_DCDC1,
  AXP2101_RAIL_DCDC2,
  AXP2101_RAIL_DCDC3,
  AXP2101_RAIL_DCDC4,
  AXP2101_RAIL_DCDC5,
  AXP2101_RAIL_ALDO1,
  AXP2101_RAIL_ALDO2,
  AXP2101_RAIL_ALDO3,
  AXP2101_RAIL_ALDO4,
  AXP2101_RAIL_BLDO1,
  AXP2101_RAIL_BLDO2,
  AXP2101_RAIL_DLDO1,
  AXP2101_RAIL_DLDO2,
  AXP2101_RAIL_CPUSLDO,
  AXP2101_RAIL_VRTC,
};

const char *rail_to_str(AXP2101Rail rail);

/**
 * AXP2101 system PMIC, talked to directly over I2C.
 */
class AXP2101Component : public PollingComponent, public i2c::I2CDevice {
public:
  void set_batteryvoltage_sensor(sensor::Sensor *batteryvoltage_sensor) {
    this->batteryvoltage_sensor_ = batteryvoltage_sensor;
  }
  void set_batterylevel_sensor(sensor::Sensor *batterylevel_sensor) {
    this->batterylevel_sensor_ = batterylevel_sensor;
  }
  void set_batterycharging_bsensor(binary_sensor::BinarySensor *batterycharging_bsensor) {
    this->batterycharging_bsensor_ = batterycharging_bsensor;
  }
  void set_model(AXP2101Model model) { this->model_ = model; }

  /// Backlight brightness 0.0 (off) to 1.0; safe to call before setup.
  void set_brightness(float brightness) {
    this->brightness_ = clamp(brightness, 0.0f, 1.0f);
    this->apply_brightness_();
  }
  float get_brightness() const { return this->brightness_; }

  bool set_rail_state(AXP2101Rail rail, bool state);
  bool get_rail_state(AXP2101Rail rail);
  bool set_rail_voltage(AXP2101Rail rail, uint16_t millivolts);
  uint16_t get_rail_voltage(AXP2101Rail rail);

#ifdef USE_SWITCH
  /// Attach a switch to a power output; a non-zero voltage_mv is programmed at setup.
  void register_rail_switch(AXP2101Rail rail, switch_::Switch *sw, uint16_t voltage_mv);
#endif

  // ========== INTERNAL METHODS ==========
  // (In most use cases you won't need these)
  void setup() override;
  void dump_config() override;
  float get_setup_priority() const override;
  void update() override;

protected:
  /// Single register access through the ESPHome I2C device
  uint8_t read_reg_(uint8_t reg, bool *ok = nullptr);
  bool write_reg_(uint8_t reg, uint8_t value);
  /// Read-modify-write the bits selected by mask
  bool update_reg_(uint8_t reg, uint8_t mask, uint8_t value);
  bool set_bit_(uint8_t reg, uint8_t bit, bool value);

  bool battery_connected_();
  /// Battery voltage in mV, 0 when no battery is present
  uint16_t battery_voltage_mv_();
  uint8_t battery_percent_();
  bool is_charging_();

  /// Set the VSYS shutdown voltage, 2600 mV to 3300 mV in 100 mV steps
  bool set_sys_power_down_voltage_(uint16_t millivolts);

  void setup_board_();
  void log_rails_();
  void apply_brightness_();
  static std::string get_startup_reason_();

#ifdef USE_SWITCH
  struct RailSwitch {
    AXP2101Rail rail;
    switch_::Switch *sw;
    uint16_t voltage_mv;
  };
  std::vector<RailSwitch> rail_switches_;
#endif

  sensor::Sensor *batteryvoltage_sensor_{nullptr};
  sensor::Sensor *batterylevel_sensor_{nullptr};
  binary_sensor::BinarySensor *batterycharging_bsensor_{nullptr};
  float brightness_{1.0f};
  int16_t curr_backlight_mv_{-1};
  AXP2101Model model_{AXP2101_M5CORE2};
  bool pmu_ready_{false};
};

}  // namespace axp2101
}  // namespace esphome
