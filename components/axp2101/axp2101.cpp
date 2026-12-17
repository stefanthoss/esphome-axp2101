#include "axp2101.h"

#include "esphome/core/log.h"

#ifdef USE_ESP32
#include "esp_sleep.h"
#include "esp_system.h"
#endif

namespace esphome {
namespace axp2101 {

static const char *const TAG = "axp2101";

// Register map of the X-Powers AXP2101
static const uint8_t AXP2101_CHIP_ID = 0x4A;
static const uint8_t REG_STATUS1 = 0x00;
static const uint8_t REG_STATUS2 = 0x01;
static const uint8_t REG_IC_TYPE = 0x03;
static const uint8_t REG_INPUT_VOL_LIMIT = 0x15;
static const uint8_t REG_INPUT_CUR_LIMIT = 0x16;
static const uint8_t REG_CHARGE_CTRL = 0x18;
static const uint8_t REG_DC_OVP_UVP_CTRL = 0x23;
static const uint8_t REG_VOFF_SET = 0x24;
static const uint8_t REG_PEKEY_CTRL = 0x27;
static const uint8_t REG_ADC_CTRL = 0x30;
static const uint8_t REG_ADC_BAT_VOL_H = 0x34;
static const uint8_t REG_ADC_BAT_VOL_L = 0x35;
static const uint8_t REG_IRQ_ENABLE1 = 0x40;
static const uint8_t REG_IRQ_ENABLE2 = 0x41;
static const uint8_t REG_IRQ_ENABLE3 = 0x42;
static const uint8_t REG_IRQ_STATUS1 = 0x48;
static const uint8_t REG_IRQ_STATUS2 = 0x49;
static const uint8_t REG_IRQ_STATUS3 = 0x4A;
static const uint8_t REG_TS_PIN_CTRL = 0x50;
static const uint8_t REG_IPRECHG_SET = 0x61;
static const uint8_t REG_ICC_CHG_SET = 0x62;
static const uint8_t REG_ITERM_CHG_SET = 0x63;
static const uint8_t REG_CV_CHG_VOL_SET = 0x64;
static const uint8_t REG_BAT_DET_CTRL = 0x68;
static const uint8_t REG_CHGLED_SET = 0x69;
static const uint8_t REG_BTN_BAT_VOL_SET = 0x6A;
static const uint8_t REG_DCDC_ENABLE = 0x80;
static const uint8_t REG_DCDC1_VOL_SET = 0x82;
static const uint8_t REG_DCDC2_VOL_SET = 0x83;
static const uint8_t REG_DCDC3_VOL_SET = 0x84;
static const uint8_t REG_DCDC4_VOL_SET = 0x85;
static const uint8_t REG_DCDC5_VOL_SET = 0x86;
static const uint8_t REG_LDO_ENABLE0 = 0x90;
static const uint8_t REG_LDO_ENABLE1 = 0x91;
static const uint8_t REG_ALDO1_VOL_SET = 0x92;
static const uint8_t REG_ALDO2_VOL_SET = 0x93;
static const uint8_t REG_ALDO3_VOL_SET = 0x94;
static const uint8_t REG_ALDO4_VOL_SET = 0x95;
static const uint8_t REG_BLDO1_VOL_SET = 0x96;
static const uint8_t REG_BLDO2_VOL_SET = 0x97;
static const uint8_t REG_CPUSLDO_VOL_SET = 0x98;
static const uint8_t REG_DLDO1_VOL_SET = 0x99;
static const uint8_t REG_DLDO2_VOL_SET = 0x9A;
static const uint8_t REG_BAT_PERCENT = 0xA4;

/**
 * One programmable stretch of a rail's output voltage. The register field holds
 * `base + (millivolts - min_mv) / step_mv`, so a rail whose field is not contiguous
 * simply lists several stretches.
 */
struct RailRange {
  uint16_t min_mv;
  uint16_t max_mv;
  uint16_t step_mv;
  uint16_t base;
};

struct RailInfo {
  uint8_t enable_reg;
  uint8_t enable_bit;
  uint8_t voltage_reg;
  uint8_t voltage_mask;
  uint8_t num_ranges;
  RailRange ranges[3];
};

// Indexed by AXP2101Rail
static const RailInfo RAIL_INFOS[] = {
    {REG_DCDC_ENABLE, 0, REG_DCDC1_VOL_SET, 0x1F, 1, {{1500, 3400, 100, 0}}},
    {REG_DCDC_ENABLE, 1, REG_DCDC2_VOL_SET, 0x7F, 2, {{500, 1200, 10, 0}, {1220, 1540, 20, 71}}},
    {REG_DCDC_ENABLE, 2, REG_DCDC3_VOL_SET, 0x7F, 3,
     {{500, 1200, 10, 0}, {1220, 1540, 20, 71}, {1600, 3400, 100, 88}}},
    {REG_DCDC_ENABLE, 3, REG_DCDC4_VOL_SET, 0x7F, 2, {{500, 1200, 10, 0}, {1220, 1840, 20, 71}}},
    {REG_DCDC_ENABLE, 4, REG_DCDC5_VOL_SET, 0x1F, 2,
     {{1200, 1200, 100, 0x19}, {1400, 3700, 100, 0}}},
    {REG_LDO_ENABLE0, 0, REG_ALDO1_VOL_SET, 0x1F, 1, {{500, 3500, 100, 0}}},
    {REG_LDO_ENABLE0, 1, REG_ALDO2_VOL_SET, 0x1F, 1, {{500, 3500, 100, 0}}},
    {REG_LDO_ENABLE0, 2, REG_ALDO3_VOL_SET, 0x1F, 1, {{500, 3500, 100, 0}}},
    {REG_LDO_ENABLE0, 3, REG_ALDO4_VOL_SET, 0x1F, 1, {{500, 3500, 100, 0}}},
    {REG_LDO_ENABLE0, 4, REG_BLDO1_VOL_SET, 0x1F, 1, {{500, 3500, 100, 0}}},
    {REG_LDO_ENABLE0, 5, REG_BLDO2_VOL_SET, 0x1F, 1, {{500, 3500, 100, 0}}},
    {REG_LDO_ENABLE0, 7, REG_DLDO1_VOL_SET, 0x1F, 1, {{500, 3400, 100, 0}}},
    {REG_LDO_ENABLE1, 0, REG_DLDO2_VOL_SET, 0x1F, 1, {{500, 3400, 100, 0}}},
    {REG_LDO_ENABLE0, 6, REG_CPUSLDO_VOL_SET, 0x1F, 1, {{500, 1400, 50, 0}}},
    // VRTC is the trickle charge for the RTC backup cell, not a logic supply
    {REG_CHARGE_CTRL, 2, REG_BTN_BAT_VOL_SET, 0x07, 1, {{2600, 3300, 100, 0}}},
};
static constexpr size_t NUM_RAILS = sizeof(RAIL_INFOS) / sizeof(RAIL_INFOS[0]);
static_assert(NUM_RAILS == static_cast<size_t>(AXP2101_RAIL_VRTC) + 1,
              "RAIL_INFOS must cover every AXP2101Rail");

static const RailInfo &rail_info(AXP2101Rail rail) { return RAIL_INFOS[rail]; }

const char *rail_to_str(AXP2101Rail rail) {
  switch (rail) {
    case AXP2101_RAIL_DCDC1:
      return "DCDC1";
    case AXP2101_RAIL_DCDC2:
      return "DCDC2";
    case AXP2101_RAIL_DCDC3:
      return "DCDC3";
    case AXP2101_RAIL_DCDC4:
      return "DCDC4";
    case AXP2101_RAIL_DCDC5:
      return "DCDC5";
    case AXP2101_RAIL_ALDO1:
      return "ALDO1";
    case AXP2101_RAIL_ALDO2:
      return "ALDO2";
    case AXP2101_RAIL_ALDO3:
      return "ALDO3";
    case AXP2101_RAIL_ALDO4:
      return "ALDO4";
    case AXP2101_RAIL_BLDO1:
      return "BLDO1";
    case AXP2101_RAIL_BLDO2:
      return "BLDO2";
    case AXP2101_RAIL_DLDO1:
      return "DLDO1";
    case AXP2101_RAIL_DLDO2:
      return "DLDO2";
    case AXP2101_RAIL_CPUSLDO:
      return "CPUSLDO";
    case AXP2101_RAIL_VRTC:
      return "VRTC";
  }
  return "UNKNOWN";
}

uint8_t AXP2101Component::read_reg_(uint8_t reg, bool *ok) {
  uint8_t value = 0;
  const bool success = this->read_byte(reg, &value);
  if (ok != nullptr) {
    *ok = success;
  }
  if (!success) {
    ESP_LOGW(TAG, "Reading register 0x%02X failed", reg);
  }
  return value;
}

bool AXP2101Component::write_reg_(uint8_t reg, uint8_t value) {
  if (!this->write_byte(reg, value)) {
    ESP_LOGW(TAG, "Writing register 0x%02X failed", reg);
    return false;
  }
  return true;
}

bool AXP2101Component::update_reg_(uint8_t reg, uint8_t mask, uint8_t value) {
  bool ok = true;
  const uint8_t current = this->read_reg_(reg, &ok);
  if (!ok) {
    return false;
  }
  return this->write_reg_(reg, (current & ~mask) | (value & mask));
}

bool AXP2101Component::set_bit_(uint8_t reg, uint8_t bit, bool value) {
  return this->update_reg_(reg, 1 << bit, value ? 1 << bit : 0);
}

bool AXP2101Component::set_rail_state(AXP2101Rail rail, bool state) {
  const RailInfo &info = rail_info(rail);
  const bool ok = this->set_bit_(info.enable_reg, info.enable_bit, state);
  if (!ok) {
    ESP_LOGW(TAG, "Failed to %s rail %s", state ? "enable" : "disable", rail_to_str(rail));
  }
  return ok;
}

bool AXP2101Component::get_rail_state(AXP2101Rail rail) {
  const RailInfo &info = rail_info(rail);
  return (this->read_reg_(info.enable_reg) & (1 << info.enable_bit)) != 0;
}

bool AXP2101Component::set_rail_voltage(AXP2101Rail rail, uint16_t millivolts) {
  const RailInfo &info = rail_info(rail);
  uint8_t value = 0;
  bool valid = false;
  for (uint8_t i = 0; i < info.num_ranges; i++) {
    const RailRange &range = info.ranges[i];
    if (millivolts < range.min_mv || millivolts > range.max_mv ||
        (millivolts - range.min_mv) % range.step_mv != 0) {
      continue;
    }
    value = range.base + (millivolts - range.min_mv) / range.step_mv;
    valid = true;
    break;
  }
  if (!valid) {
    ESP_LOGW(TAG, "Failed to set %s to %u mV", rail_to_str(rail), millivolts);
    return false;
  }

  const bool ok = this->update_reg_(info.voltage_reg, info.voltage_mask, value);
  if (!ok) {
    ESP_LOGW(TAG, "Failed to set %s to %u mV", rail_to_str(rail), millivolts);
  }
  return ok;
}

uint16_t AXP2101Component::get_rail_voltage(AXP2101Rail rail) {
  const RailInfo &info = rail_info(rail);
  const uint8_t value = this->read_reg_(info.voltage_reg) & info.voltage_mask;
  for (uint8_t i = 0; i < info.num_ranges; i++) {
    const RailRange &range = info.ranges[i];
    const uint8_t last = range.base + (range.max_mv - range.min_mv) / range.step_mv;
    if (value >= range.base && value <= last) {
      return range.min_mv + (value - range.base) * range.step_mv;
    }
  }
  return 0;
}

bool AXP2101Component::set_sys_power_down_voltage_(uint16_t millivolts) {
  if (millivolts < 2600 || millivolts > 3300 || millivolts % 100 != 0) {
    ESP_LOGW(TAG, "VSYS shutdown voltage must be 2600-3300 mV in 100 mV steps, got %u mV",
             millivolts);
    return false;
  }
  return this->update_reg_(REG_VOFF_SET, 0x07, (millivolts - 2600) / 100);
}

bool AXP2101Component::battery_connected_() { return (this->read_reg_(REG_STATUS1) & 0x08) != 0; }

uint16_t AXP2101Component::battery_voltage_mv_() {
  if (!this->battery_connected_()) {
    return 0;
  }
  // 13-bit ADC result, top 5 bits and low 8 bits in separate registers
  const uint8_t high = this->read_reg_(REG_ADC_BAT_VOL_H);
  const uint8_t low = this->read_reg_(REG_ADC_BAT_VOL_L);
  return ((high & 0x1F) << 8) | low;
}

uint8_t AXP2101Component::battery_percent_() { return this->read_reg_(REG_BAT_PERCENT); }

bool AXP2101Component::is_charging_() {
  // STATUS2<7:5> charge status: 0 standby, 1 charging, 2 discharge
  return (this->read_reg_(REG_STATUS2) >> 5) == 0x01;
}

// M5Stack Core2 V1.1 rail defaults. state: 1 enable, -1 disable, 0 leave as the PMIC
// came up. ALDO3 (speaker amplifier) and DLDO1 (vibration motor) are parked: the PMIC
// keeps its outputs across a restart and a powered amplifier hisses while its input
// floats. DLDO1 keeps the 500 mV M5Stack's firmware runs the motor at; the switch's
// `voltage` raises it.
struct BoardRailSetting {
  AXP2101Rail rail;
  uint16_t voltage_mv;
  int8_t state;
};

static const BoardRailSetting CORE2_RAILS[] = {
    {AXP2101_RAIL_DCDC1, 3300, 0},
    {AXP2101_RAIL_DCDC2, 1000, 1},
    {AXP2101_RAIL_DCDC3, 3300, 1},
    {AXP2101_RAIL_DCDC4, 1000, 1},
    {AXP2101_RAIL_DCDC5, 3300, 1},
    {AXP2101_RAIL_ALDO1, 3300, 1},
    {AXP2101_RAIL_ALDO2, 3300, 1},
    {AXP2101_RAIL_ALDO3, 3300, -1},
    {AXP2101_RAIL_ALDO4, 3300, 1},
    {AXP2101_RAIL_BLDO1, 3300, 1},
    {AXP2101_RAIL_BLDO2, 3300, 1},
    {AXP2101_RAIL_DLDO1, 500, -1},
    {AXP2101_RAIL_DLDO2, 0, 0},
    {AXP2101_RAIL_CPUSLDO, 1000, 1},
};

void AXP2101Component::setup_board_() {
  switch (this->model_) {
    case AXP2101_M5CORE2:
      for (const auto &setting : CORE2_RAILS) {
        if (setting.voltage_mv != 0) {
          this->set_rail_voltage(setting.rail, setting.voltage_mv);
        }
        if (setting.state != 0) {
          this->set_rail_state(setting.rail, setting.state > 0);
        }
      }
      break;
  }
}

void AXP2101Component::log_rails_() {
  for (size_t i = 0; i < NUM_RAILS; i++) {
    const AXP2101Rail rail = static_cast<AXP2101Rail>(i);
    const bool on = this->get_rail_state(rail);
    ESP_LOGCONFIG(TAG, "  %-7s %s  %4u mV", rail_to_str(rail), on ? "+" : "-",
                  this->get_rail_voltage(rail));
  }
}

#ifdef USE_SWITCH
void AXP2101Component::register_rail_switch(AXP2101Rail rail, switch_::Switch *sw,
                                            uint16_t voltage_mv) {
  this->rail_switches_.push_back({rail, sw, voltage_mv});
}
#endif

void AXP2101Component::setup() {
  const uint8_t chip_id = this->read_reg_(REG_IC_TYPE);
  if (chip_id != AXP2101_CHIP_ID) {
    ESP_LOGE(TAG, "No AXP2101 at address 0x%02X (chip ID 0x%02X, expected 0x%02X)",
             this->get_i2c_address(), chip_id, AXP2101_CHIP_ID);
    this->mark_failed();
    return;
  }
  ESP_LOGCONFIG(TAG, "AXP2101 found (chip ID 0x%02X)", chip_id);
  ESP_LOGCONFIG(TAG, "Startup reason: %s", get_startup_reason_().c_str());

  // Power the PMIC down when VBUS sags below 4.36 V or draws more than 1500 mA
  this->update_reg_(REG_INPUT_VOL_LIMIT, 0x0F, 6);
  this->update_reg_(REG_INPUT_CUR_LIMIT, 0x07, 4);

  // Shut the system down no earlier than 2600 mV, range is 2600-3300 mV
  this->set_sys_power_down_voltage_(2600);
  const uint16_t voff_mv = 2600 + (this->read_reg_(REG_VOFF_SET) & 0x07) * 100;
  ESP_LOGCONFIG(TAG, "VSYS shutdown voltage: %u mV", voff_mv);

  // A DCDC output dipping below 85 % - an inrush, or the switch-over between battery and
  // VBUS - would otherwise shut the PMIC off until the power key is held. Let the ESP32
  // brown out and restart instead, over-voltage protection stays on.
  this->update_reg_(REG_DC_OVP_UVP_CTRL, 0x1F, 0x00);

  // PEKEY: 128 ms press powers on, 4 s press powers off
  this->update_reg_(REG_PEKEY_CTRL, 0x0F, 0x00);

  // The board has no battery temperature sensor; a floating TS pin stops charging
  this->update_reg_(REG_TS_PIN_CTRL, 0x1F, 0x10);

  // ADC: battery voltage, VBUS, system voltage and die temperature, TS input off
  this->update_reg_(REG_ADC_CTRL, 0x1F, 0x1D);
  this->set_bit_(REG_BAT_DET_CTRL, 0, true);

  // Charge profile: 50 mA precharge, 200 mA constant current, 25 mA termination, 4.1 V target
  this->update_reg_(REG_IPRECHG_SET, 0x0F, 2);
  this->update_reg_(REG_ICC_CHG_SET, 0x1F, 5);
  this->update_reg_(REG_ITERM_CHG_SET, 0x0F, 1);
  this->update_reg_(REG_CV_CHG_VOL_SET, 0x07, 1);

  // Charging LED off, bits 0 and 2 hand the LED to software control
  this->update_reg_(REG_CHGLED_SET, 0x37, 0x05);

  // Nothing consumes PMIC interrupts; leave the IRQ pin deasserted
  this->write_reg_(REG_IRQ_ENABLE1, 0x00);
  this->write_reg_(REG_IRQ_ENABLE2, 0x00);
  this->write_reg_(REG_IRQ_ENABLE3, 0x00);
  this->write_reg_(REG_IRQ_STATUS1, 0xFF);
  this->write_reg_(REG_IRQ_STATUS2, 0xFF);
  this->write_reg_(REG_IRQ_STATUS3, 0xFF);

  // Watchdog stays off, nothing feeds it; its interrupt went with the ones above
  this->set_bit_(REG_CHARGE_CTRL, 0, false);

  // Trickle charge the RTC backup cell at 3.3 V
  this->set_rail_state(AXP2101_RAIL_VRTC, true);
  this->set_rail_voltage(AXP2101_RAIL_VRTC, 3300);

  this->setup_board_();

  this->pmu_ready_ = true;
  this->apply_brightness_();
  this->log_rails_();

#ifdef USE_SWITCH
  for (auto &entry : this->rail_switches_) {
    if (entry.voltage_mv != 0) {
      this->set_rail_voltage(entry.rail, entry.voltage_mv);
    }
    // Restore mode decides, otherwise show what the PMIC came up with.
    entry.sw->restore(this->get_rail_state(entry.rail));
  }
#endif
}

void AXP2101Component::dump_config() {
  ESP_LOGCONFIG(TAG, "AXP2101:");
  LOG_I2C_DEVICE(this);
  ESP_LOGCONFIG(TAG, "  Model: %s", this->model_ == AXP2101_M5CORE2 ? "M5CORE2" : "UNKNOWN");
  ESP_LOGCONFIG(TAG, "  Brightness: %.0f%%", 100.0f * this->brightness_);
  LOG_SENSOR("  ", "Battery Voltage", this->batteryvoltage_sensor_);
  LOG_SENSOR("  ", "Battery Level", this->batterylevel_sensor_);
  LOG_BINARY_SENSOR("  ", "Battery Charging", this->batterycharging_bsensor_);
}

float AXP2101Component::get_setup_priority() const { return setup_priority::DATA; }

void AXP2101Component::update() {
  if (this->batteryvoltage_sensor_ != nullptr || this->batterylevel_sensor_ != nullptr) {
    const float vbat = this->battery_voltage_mv_();
    ESP_LOGD(TAG, "Got Battery Voltage=%f", vbat);

    if (this->batteryvoltage_sensor_ != nullptr) {
      this->batteryvoltage_sensor_->publish_state(vbat / 1000.);
    }

    if (this->batterylevel_sensor_ != nullptr) {
      // The gauge learns the battery curve and calibrates after a charge and discharge
      // cycle, so early readings can be off.
      const float batterylevel = this->battery_connected_() ? this->battery_percent_() : 0.0f;
      ESP_LOGD(TAG, "Got Battery Level=%f", batterylevel);
      this->batterylevel_sensor_->publish_state(clamp(batterylevel, 0.0f, 100.0f));
    }
  }

  if (this->batterycharging_bsensor_ != nullptr) {
    const bool charging = this->is_charging_();
    ESP_LOGD(TAG, "Got Battery Charging=%s", YESNO(charging));
    this->batterycharging_bsensor_->publish_state(charging);
  }

  this->apply_brightness_();
}

void AXP2101Component::apply_brightness_() {
  if (!this->pmu_ready_) {
    return;
  }

  switch (this->model_) {
    case AXP2101_M5CORE2: {
      // No PWM output on the AXP2101: dim by programming the BLDO1 voltage
      const uint16_t c_min_mv = 1800;
      const uint16_t c_max_mv = 3300;
      int16_t millivolts = -1;
      if (this->brightness_ > 0.0f) {
        millivolts = c_min_mv + static_cast<uint16_t>(this->brightness_ * (c_max_mv - c_min_mv));
        millivolts = (millivolts / 100) * 100;
      }

      // Light transitions call this constantly, skip unchanged settings.
      if (millivolts == this->curr_backlight_mv_) {
        return;
      }
      this->curr_backlight_mv_ = millivolts;

      if (millivolts < 0) {
        ESP_LOGD(TAG, "Backlight off");
        this->set_rail_state(AXP2101_RAIL_BLDO1, false);
        break;
      }

      ESP_LOGD(TAG, "Backlight brightness=%.0f%% -> BLDO1 %d mV", this->brightness_ * 100.0f,
               millivolts);
      this->set_rail_voltage(AXP2101_RAIL_BLDO1, millivolts);
      this->set_rail_state(AXP2101_RAIL_BLDO1, true);
      break;
    }
  }
}

std::string AXP2101Component::get_startup_reason_() {
#ifdef USE_ESP32
  const esp_reset_reason_t reason = esp_reset_reason();
  if (reason == ESP_RST_DEEPSLEEP) {
    switch (esp_sleep_get_wakeup_cause()) {
      case ESP_SLEEP_WAKEUP_EXT0:
        return "ESP_SLEEP_WAKEUP_EXT0";
      case ESP_SLEEP_WAKEUP_EXT1:
        return "ESP_SLEEP_WAKEUP_EXT1";
      case ESP_SLEEP_WAKEUP_TIMER:
        return "ESP_SLEEP_WAKEUP_TIMER";
      case ESP_SLEEP_WAKEUP_TOUCHPAD:
        return "ESP_SLEEP_WAKEUP_TOUCHPAD";
      case ESP_SLEEP_WAKEUP_ULP:
        return "ESP_SLEEP_WAKEUP_ULP";
      case ESP_SLEEP_WAKEUP_GPIO:
        return "ESP_SLEEP_WAKEUP_GPIO";
      case ESP_SLEEP_WAKEUP_UART:
        return "ESP_SLEEP_WAKEUP_UART";
      default:
        return "WAKEUP_UNKNOWN_REASON";
    }
  }

  switch (reason) {
    case ESP_RST_UNKNOWN:
      return "ESP_RST_UNKNOWN";
    case ESP_RST_POWERON:
      return "ESP_RST_POWERON";
    case ESP_RST_EXT:
      return "ESP_RST_EXT";
    case ESP_RST_SW:
      return "ESP_RST_SW";
    case ESP_RST_PANIC:
      return "ESP_RST_PANIC";
    case ESP_RST_INT_WDT:
      return "ESP_RST_INT_WDT";
    case ESP_RST_TASK_WDT:
      return "ESP_RST_TASK_WDT";
    case ESP_RST_WDT:
      return "ESP_RST_WDT";
    case ESP_RST_BROWNOUT:
      return "ESP_RST_BROWNOUT";
    case ESP_RST_SDIO:
      return "ESP_RST_SDIO";
    default:
      return "RESET_UNKNOWN_REASON";
  }
#else
  return "RESET_UNKNOWN_REASON";
#endif
}

}  // namespace axp2101
}  // namespace esphome
