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

#define XPOWERS_CHIP_AXP2101
#include "XPowersLib.h"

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

class AXP2101Component : public PollingComponent, public i2c::I2CDevice {
public:
  void set_batteryvoltage_sensor(sensor::Sensor *batteryvoltage_sensor) { batteryvoltage_sensor_ = batteryvoltage_sensor; }
  void set_batterylevel_sensor(sensor::Sensor *batterylevel_sensor) { batterylevel_sensor_ = batterylevel_sensor; }
  void set_batterycharging_bsensor(binary_sensor::BinarySensor *batterycharging_bsensor) { batterycharging_bsensor_ = batterycharging_bsensor; }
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

private:
    static std::string GetStartupReason();

protected:
    void apply_brightness_();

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

    bool  GetBatState();
    uint8_t  GetBatData();

    void  EnableCoulombcounter(void);
    void  DisableCoulombcounter(void);
    void  StopCoulombcounter(void);
    void  ClearCoulombcounter(void);
    uint32_t GetCoulombchargeData(void);
    uint32_t GetCoulombdischargeData(void);
    float GetCoulombData(void);

    uint16_t GetVbatData(void) __attribute__((deprecated));
    uint16_t GetIchargeData(void) __attribute__((deprecated));
    uint16_t GetIdischargeData(void) __attribute__((deprecated));
    uint16_t GetTempData(void) __attribute__((deprecated));
    uint32_t GetPowerbatData(void) __attribute__((deprecated));
    uint16_t GetVinData(void) __attribute__((deprecated));
    uint16_t GetIinData(void) __attribute__((deprecated));
    uint16_t GetVusbinData(void) __attribute__((deprecated));
    uint16_t GetIusbinData(void) __attribute__((deprecated));
    uint16_t GetVapsData(void) __attribute__((deprecated));
    uint8_t GetBtnPress(void);

    // -- sleep
    void SetSleep(void);
    void DeepSleep(uint64_t time_in_us = 0);
    void LightSleep(uint64_t time_in_us = 0);

    // void SetChargeVoltage( uint8_t );
    void  SetChargeCurrent( uint8_t );
    float GetBatCurrent();
    float GetVinVoltage();
    float GetVinCurrent();
    float GetVBusVoltage();
    float GetVBusCurrent();
    float GetTempInAXP2101();
    float GetBatPower();
    float GetBatChargeCurrent();
    float GetAPSVoltage();
    float GetBatCoulombInput();
    float GetBatCoulombOut();
    uint8_t GetWarningLevel(void);
    void SetCoulombClear();
    void SetLDO2( bool State );
    void SetLDO3( bool State );
    void SetAdcState(bool State);

    void PowerOff();


    void Write1Byte( uint8_t Addr ,  uint8_t Data );
    uint8_t Read8bit( uint8_t Addr );
    uint16_t Read12Bit( uint8_t Addr);
    uint16_t Read13Bit( uint8_t Addr);
    uint16_t Read16bit( uint8_t Addr );
    uint32_t Read24bit( uint8_t Addr );
    uint32_t Read32bit( uint8_t Addr );
    void ReadBuff( uint8_t Addr , uint8_t Size , uint8_t *Buff );
};

}  // namespace axp2101
}  // namespace esphome
