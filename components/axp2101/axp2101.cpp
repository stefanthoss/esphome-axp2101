#include "axp2101.h"
#include "esp_sleep.h"
#include "esphome/core/log.h"
#include <Esp.h>

namespace esphome {
namespace axp2101 {

static const char *TAG = "axp2101.sensor";

static i2c::I2CDevice *pmu_i2c_device = nullptr;

// Go through the ESPHome I2C device so the configured bus and address are honoured
static int pmu_read_reg(uint8_t, uint8_t reg, uint8_t *data, uint8_t len) {
  if (pmu_i2c_device == nullptr) {
    return -1;
  }
  return pmu_i2c_device->read_bytes(reg, data, len) ? 0 : -1;
}

static int pmu_write_reg(uint8_t, uint8_t reg, uint8_t *data, uint8_t len) {
  if (pmu_i2c_device == nullptr) {
    return -1;
  }
  if (len == 1) {
    return pmu_i2c_device->write_byte(reg, data[0]) ? 0 : -1;
  }
  return pmu_i2c_device->write_bytes(reg, data, len) ? 0 : -1;
}

static XPowersPMU PMU(AXP2101_SLAVE_ADDRESS, pmu_read_reg, pmu_write_reg);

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

// XPowersLib's generic channel API is protected, so map each rail onto its per-output methods.
#define AXP2101_RAIL_ON_OFF(rail, on, off) \
  case rail: \
    ok = state ? PMU.on() : PMU.off(); \
    break;

#ifdef USE_SWITCH
void AXP2101Component::register_rail_switch(AXP2101Rail rail, switch_::Switch *sw, uint16_t voltage_mv) {
    this->rail_switches_.push_back({rail, sw, voltage_mv});
}
#endif

bool AXP2101Component::set_rail_state(AXP2101Rail rail, bool state) {
  bool ok = false;
  switch (rail) {
    AXP2101_RAIL_ON_OFF(AXP2101_RAIL_DCDC1, enableDC1, disableDC1)
    AXP2101_RAIL_ON_OFF(AXP2101_RAIL_DCDC2, enableDC2, disableDC2)
    AXP2101_RAIL_ON_OFF(AXP2101_RAIL_DCDC3, enableDC3, disableDC3)
    AXP2101_RAIL_ON_OFF(AXP2101_RAIL_DCDC4, enableDC4, disableDC4)
    AXP2101_RAIL_ON_OFF(AXP2101_RAIL_DCDC5, enableDC5, disableDC5)
    AXP2101_RAIL_ON_OFF(AXP2101_RAIL_ALDO1, enableALDO1, disableALDO1)
    AXP2101_RAIL_ON_OFF(AXP2101_RAIL_ALDO2, enableALDO2, disableALDO2)
    AXP2101_RAIL_ON_OFF(AXP2101_RAIL_ALDO3, enableALDO3, disableALDO3)
    AXP2101_RAIL_ON_OFF(AXP2101_RAIL_ALDO4, enableALDO4, disableALDO4)
    AXP2101_RAIL_ON_OFF(AXP2101_RAIL_BLDO1, enableBLDO1, disableBLDO1)
    AXP2101_RAIL_ON_OFF(AXP2101_RAIL_BLDO2, enableBLDO2, disableBLDO2)
    AXP2101_RAIL_ON_OFF(AXP2101_RAIL_DLDO1, enableDLDO1, disableDLDO1)
    AXP2101_RAIL_ON_OFF(AXP2101_RAIL_DLDO2, enableDLDO2, disableDLDO2)
    AXP2101_RAIL_ON_OFF(AXP2101_RAIL_CPUSLDO, enableCPUSLDO, disableCPUSLDO)
    AXP2101_RAIL_ON_OFF(AXP2101_RAIL_VRTC, enableButtonBatteryCharge, disableButtonBatteryCharge)
  }
#undef AXP2101_RAIL_ON_OFF

  if (!ok) {
    ESP_LOGW(TAG, "Failed to %s rail %s", state ? "enable" : "disable", rail_to_str(rail));
  }
  return ok;
}

#define AXP2101_RAIL_STATE(rail, query) \
  case rail: \
    return PMU.query();

bool AXP2101Component::get_rail_state(AXP2101Rail rail) {
  switch (rail) {
    AXP2101_RAIL_STATE(AXP2101_RAIL_DCDC1, isEnableDC1)
    AXP2101_RAIL_STATE(AXP2101_RAIL_DCDC2, isEnableDC2)
    AXP2101_RAIL_STATE(AXP2101_RAIL_DCDC3, isEnableDC3)
    AXP2101_RAIL_STATE(AXP2101_RAIL_DCDC4, isEnableDC4)
    AXP2101_RAIL_STATE(AXP2101_RAIL_DCDC5, isEnableDC5)
    AXP2101_RAIL_STATE(AXP2101_RAIL_ALDO1, isEnableALDO1)
    AXP2101_RAIL_STATE(AXP2101_RAIL_ALDO2, isEnableALDO2)
    AXP2101_RAIL_STATE(AXP2101_RAIL_ALDO3, isEnableALDO3)
    AXP2101_RAIL_STATE(AXP2101_RAIL_ALDO4, isEnableALDO4)
    AXP2101_RAIL_STATE(AXP2101_RAIL_BLDO1, isEnableBLDO1)
    AXP2101_RAIL_STATE(AXP2101_RAIL_BLDO2, isEnableBLDO2)
    AXP2101_RAIL_STATE(AXP2101_RAIL_DLDO1, isEnableDLDO1)
    AXP2101_RAIL_STATE(AXP2101_RAIL_DLDO2, isEnableDLDO2)
    AXP2101_RAIL_STATE(AXP2101_RAIL_CPUSLDO, isEnableCPUSLDO)
    AXP2101_RAIL_STATE(AXP2101_RAIL_VRTC, isEnableButtonBatteryCharge)
  }
#undef AXP2101_RAIL_STATE

  return false;
}

#define AXP2101_RAIL_VOLTAGE(rail, set) \
  case rail: \
    ok = PMU.set(millivolts); \
    break;

bool AXP2101Component::set_rail_voltage(AXP2101Rail rail, uint16_t millivolts) {
  bool ok = false;
  switch (rail) {
    AXP2101_RAIL_VOLTAGE(AXP2101_RAIL_DCDC1, setDC1Voltage)
    AXP2101_RAIL_VOLTAGE(AXP2101_RAIL_DCDC2, setDC2Voltage)
    AXP2101_RAIL_VOLTAGE(AXP2101_RAIL_DCDC3, setDC3Voltage)
    AXP2101_RAIL_VOLTAGE(AXP2101_RAIL_DCDC4, setDC4Voltage)
    AXP2101_RAIL_VOLTAGE(AXP2101_RAIL_DCDC5, setDC5Voltage)
    AXP2101_RAIL_VOLTAGE(AXP2101_RAIL_ALDO1, setALDO1Voltage)
    AXP2101_RAIL_VOLTAGE(AXP2101_RAIL_ALDO2, setALDO2Voltage)
    AXP2101_RAIL_VOLTAGE(AXP2101_RAIL_ALDO3, setALDO3Voltage)
    AXP2101_RAIL_VOLTAGE(AXP2101_RAIL_ALDO4, setALDO4Voltage)
    AXP2101_RAIL_VOLTAGE(AXP2101_RAIL_BLDO1, setBLDO1Voltage)
    AXP2101_RAIL_VOLTAGE(AXP2101_RAIL_BLDO2, setBLDO2Voltage)
    AXP2101_RAIL_VOLTAGE(AXP2101_RAIL_DLDO1, setDLDO1Voltage)
    AXP2101_RAIL_VOLTAGE(AXP2101_RAIL_DLDO2, setDLDO2Voltage)
    AXP2101_RAIL_VOLTAGE(AXP2101_RAIL_CPUSLDO, setCPUSLDOVoltage)
    AXP2101_RAIL_VOLTAGE(AXP2101_RAIL_VRTC, setButtonBatteryChargeVoltage)
  }
#undef AXP2101_RAIL_VOLTAGE

  if (!ok) {
    ESP_LOGW(TAG, "Failed to set %s to %u mV", rail_to_str(rail), millivolts);
  }
  return ok;
}

void AXP2101Component::setup()
{
    pmu_i2c_device = this;

    const uint8_t chip_id = PMU.getChipID();
    if (chip_id != XPOWERS_AXP2101_CHIP_ID) {
        ESP_LOGE(TAG, "No AXP2101 at address 0x%02X (chip ID 0x%02X, expected 0x%02X)",
                 this->get_i2c_address(), chip_id, XPOWERS_AXP2101_CHIP_ID);
        this->mark_failed();
        return;
    }
    ESP_LOGCONFIG(TAG, "AXP2101 found (chip ID 0x%02X)", chip_id);
    ESP_LOGCONFIG(TAG, "Startup reason: %s", GetStartupReason().c_str());

    // Set the minimum common working voltage of the PMU VBUS input,
    // below this value will turn off the PMU
    PMU.setVbusVoltageLimit(XPOWERS_AXP2101_VBUS_VOL_LIM_4V36);

    // Set the maximum current of the PMU VBUS input,
    // higher than this value will turn off the PMU
    PMU.setVbusCurrentLimit(XPOWERS_AXP2101_VBUS_CUR_LIM_1500MA);


    // Get the VSYS shutdown voltage
    uint16_t vol = PMU.getSysPowerDownVoltage();
    ESP_LOGCONFIG(TAG, "->  getSysPowerDownVoltage:%u", vol);

    // Set VSY off voltage as 2600mV , Adjustment range 2600mV ~ 3300mV
    PMU.setSysPowerDownVoltage(2600);

    vol = PMU.getSysPowerDownVoltage();
    ESP_LOGCONFIG(TAG, "->  getSysPowerDownVoltage:%u", vol);


    // DC1 IMAX=2A
    // 1500~3400mV,100mV/step,20steps
    PMU.setDC1Voltage(3300);
    ESP_LOGCONFIG(TAG, "DC1  : %s   Voltage:%u mV",  PMU.isEnableDC1()  ? "+" : "-", PMU.getDC1Voltage());

    // DC2 IMAX=2A
    // 500~1200mV  10mV/step,71steps
    // 1220~1540mV 20mV/step,17steps
    PMU.setDC2Voltage(1000);
    ESP_LOGCONFIG(TAG, "DC2  : %s   Voltage:%u mV",  PMU.isEnableDC2()  ? "+" : "-", PMU.getDC2Voltage());

    // DC3 IMAX = 2A
    // 500~1200mV,10mV/step,71steps
    // 1220~1540mV,20mV/step,17steps
    // 1600~3400mV,100mV/step,19steps
    PMU.setDC3Voltage(3300);
    ESP_LOGCONFIG(TAG, "DC3  : %s   Voltage:%u mV",  PMU.isEnableDC3()  ? "+" : "-", PMU.getDC3Voltage());

    // DCDC4 IMAX=1.5A
    // 500~1200mV,10mV/step,71steps
    // 1220~1840mV,20mV/step,32steps
    PMU.setDC4Voltage(1000);
    ESP_LOGCONFIG(TAG, "DC4  : %s   Voltage:%u mV",  PMU.isEnableDC4()  ? "+" : "-", PMU.getDC4Voltage());

    // DC5 IMAX=2A
    // 1200mV
    // 1400~3700mV,100mV/step,24steps
    PMU.setDC5Voltage(3300);
    ESP_LOGCONFIG(TAG, "DC5  : %s   Voltage:%u mV",  PMU.isEnableDC5()  ? "+" : "-", PMU.getDC5Voltage());

    //ALDO1 IMAX=300mA
    //500~3500mV, 100mV/step,31steps
    PMU.setALDO1Voltage(3300);

    //ALDO2 IMAX=300mA
    //500~3500mV, 100mV/step,31steps
    PMU.setALDO2Voltage(3300);

    //ALDO3 IMAX=300mA
    //500~3500mV, 100mV/step,31steps
    PMU.setALDO3Voltage(3300);

    //ALDO4 IMAX=300mA
    //500~3500mV, 100mV/step,31steps
    PMU.setALDO4Voltage(3300);

    //BLDO1 IMAX=300mA
    //500~3500mV, 100mV/step,31steps
    PMU.setBLDO1Voltage(3300);

    //BLDO2 IMAX=300mA
    //500~3500mV, 100mV/step,31steps
    PMU.setBLDO2Voltage(3300);

    //CPUSLDO IMAX=30mA
    //500~1400mV,50mV/step,19steps
    PMU.setCPUSLDOVoltage(1000);

    //DLDO1 IMAX=300mA
    //500~3400mV, 100mV/step,29steps
    PMU.setDLDO1Voltage(3300);

    //DLDO2 IMAX=300mA
    //500~1400mV, 50mV/step,2steps
    // PMU.setDLDO2Voltage(3300);


    // PMU.enableDC1();
    PMU.enableDC2();
    PMU.enableDC3();
    PMU.enableDC4();
    PMU.enableDC5();
    PMU.enableALDO1();
    PMU.enableALDO2();
    // PMU.enableALDO3(); // This is the speaker
    PMU.enableALDO4();
    PMU.enableBLDO1();
    PMU.enableBLDO2();
    PMU.enableCPUSLDO();
    // PMU.enableDLDO1(); // This is the vibration motor
    // PMU.enableDLDO2();

    // The PMIC keeps its outputs across a restart and a powered Core2 V1.1
    // amplifier hisses, so park these; registered switches drive them next.
    PMU.disableALDO3();
    PMU.disableDLDO1();

    ESP_LOGCONFIG(TAG, "DC1  : %s   Voltage:%u mV",  PMU.isEnableDC1()  ? "+" : "-", PMU.getDC1Voltage());
    ESP_LOGCONFIG(TAG, "DC2  : %s   Voltage:%u mV",  PMU.isEnableDC2()  ? "+" : "-", PMU.getDC2Voltage());
    ESP_LOGCONFIG(TAG, "DC3  : %s   Voltage:%u mV",  PMU.isEnableDC3()  ? "+" : "-", PMU.getDC3Voltage());
    ESP_LOGCONFIG(TAG, "DC4  : %s   Voltage:%u mV",  PMU.isEnableDC4()  ? "+" : "-", PMU.getDC4Voltage());
    ESP_LOGCONFIG(TAG, "DC5  : %s   Voltage:%u mV",  PMU.isEnableDC5()  ? "+" : "-", PMU.getDC5Voltage());
    ESP_LOGCONFIG(TAG, "ALDO1: %s   Voltage:%u mV",  PMU.isEnableALDO1()  ? "+" : "-", PMU.getALDO1Voltage());
    ESP_LOGCONFIG(TAG, "ALDO2: %s   Voltage:%u mV",  PMU.isEnableALDO2()  ? "+" : "-", PMU.getALDO2Voltage());
    ESP_LOGCONFIG(TAG, "ALDO3: %s   Voltage:%u mV",  PMU.isEnableALDO3()  ? "+" : "-", PMU.getALDO3Voltage());
    ESP_LOGCONFIG(TAG, "ALDO4: %s   Voltage:%u mV",  PMU.isEnableALDO4()  ? "+" : "-", PMU.getALDO4Voltage());
    ESP_LOGCONFIG(TAG, "BLDO1: %s   Voltage:%u mV",  PMU.isEnableBLDO1()  ? "+" : "-", PMU.getBLDO1Voltage());
    ESP_LOGCONFIG(TAG, "BLDO2: %s   Voltage:%u mV",  PMU.isEnableBLDO2()  ? "+" : "-", PMU.getBLDO2Voltage());
    ESP_LOGCONFIG(TAG, "CPUSLDO: %s Voltage:%u mV",  PMU.isEnableCPUSLDO() ? "+" : "-", PMU.getCPUSLDOVoltage());
    ESP_LOGCONFIG(TAG, "DLDO1: %s   Voltage:%u mV",  PMU.isEnableDLDO1()  ? "+" : "-", PMU.getDLDO1Voltage());
    ESP_LOGCONFIG(TAG, "DLDO2: %s   Voltage:%u mV",  PMU.isEnableDLDO2()  ? "+" : "-", PMU.getDLDO2Voltage());

    // Set the time of pressing the button to turn off
    PMU.setPowerKeyPressOffTime(XPOWERS_POWEROFF_4S);
    uint8_t opt = PMU.getPowerKeyPressOffTime();
    switch (opt) {
    case XPOWERS_POWEROFF_4S:
        ESP_LOGCONFIG(TAG, "PowerKeyPressOffTime: 4 Second");
        break;
    case XPOWERS_POWEROFF_6S:
        ESP_LOGCONFIG(TAG, "PowerKeyPressOffTime: 6 Second");
        break;
    case XPOWERS_POWEROFF_8S:
        ESP_LOGCONFIG(TAG, "PowerKeyPressOffTime: 8 Second");
        break;
    case XPOWERS_POWEROFF_10S:
        ESP_LOGCONFIG(TAG, "PowerKeyPressOffTime: 10 Second");
        break;
    default:
        break;
    }
    // Set the button power-on press time
    PMU.setPowerKeyPressOnTime(XPOWERS_POWERON_128MS);
    opt = PMU.getPowerKeyPressOnTime();
    switch (opt) {
    case XPOWERS_POWERON_128MS:
        ESP_LOGCONFIG(TAG, "PowerKeyPressOnTime: 128 Ms");
        break;
    case XPOWERS_POWERON_512MS:
        ESP_LOGCONFIG(TAG, "PowerKeyPressOnTime: 512 Ms");
        break;
    case XPOWERS_POWERON_1S:
        ESP_LOGCONFIG(TAG, "PowerKeyPressOnTime: 1 Second");
        break;
    case XPOWERS_POWERON_2S:
        ESP_LOGCONFIG(TAG, "PowerKeyPressOnTime: 2 Second");
        break;
    default:
        break;
    }

    // It is necessary to disable the detection function of the TS pin on the board
    // without the battery temperature detection function, otherwise it will cause abnormal charging
    PMU.disableTSPinMeasure();

    PMU.enableTemperatureMeasure();

    // Enable internal ADC detection
    PMU.enableBattDetection();
    PMU.enableVbusVoltageMeasure();
    PMU.enableBattVoltageMeasure();
    PMU.enableSystemVoltageMeasure();


    /*
      The default setting is CHGLED is automatically controlled by the PMU.
    - XPOWERS_CHG_LED_OFF,
    - XPOWERS_CHG_LED_BLINK_1HZ,
    - XPOWERS_CHG_LED_BLINK_4HZ,
    - XPOWERS_CHG_LED_ON,
    - XPOWERS_CHG_LED_CTRL_CHG,
    * */
    PMU.setChargingLedMode(XPOWERS_CHG_LED_OFF);


    // Nothing consumes PMIC interrupts; leave the IRQ pin deasserted.
    PMU.disableIRQ(XPOWERS_AXP2101_ALL_IRQ);
    PMU.clearIrqStatus();

    // Set the precharge charging current
    PMU.setPrechargeCurr(XPOWERS_AXP2101_PRECHARGE_50MA);
    // Set constant current charge current limit
    PMU.setChargerConstantCurr(XPOWERS_AXP2101_CHG_CUR_200MA);
    // Set stop charging termination current
    PMU.setChargerTerminationCurr(XPOWERS_AXP2101_CHG_ITERM_25MA);

    // Set charge cut-off voltage
    PMU.setChargeTargetVoltage(XPOWERS_AXP2101_CHG_VOL_4V1);

    // Left disabled, nothing feeds it.
    PMU.disableWatchdog();

    // Enable Button Battery charge
    PMU.enableButtonBatteryCharge();

    // Set Button Battery charge voltage
    PMU.setButtonBatteryChargeVoltage(3300);

    this->pmu_ready_ = true;
    this->apply_brightness_();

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
      const float vbat = PMU.getBattVoltage();
      ESP_LOGD(TAG, "Got Battery Voltage=%f", vbat);

      if (this->batteryvoltage_sensor_ != nullptr) {
        this->batteryvoltage_sensor_->publish_state(vbat / 1000.);
      }

      if (this->batterylevel_sensor_ != nullptr) {
        // The PMU learns the battery curve and calibrates the percentage after
        // a charge and discharge cycle, so early readings can be off
        float batterylevel;
        if (PMU.isBatteryConnect()) {
          batterylevel = PMU.getBatteryPercent();
        } else {
          batterylevel = 100.0 * ((vbat - 3.0) / (4.1 - 3.0));
        }

        batterylevel = clamp(batterylevel, 0.0f, 100.0f);
        ESP_LOGD(TAG, "Got Battery Level=%f", batterylevel);
        this->batterylevel_sensor_->publish_state(batterylevel);
      }
    }

    if (this->batterycharging_bsensor_ != nullptr) {
      bool vcharging = PMU.isCharging();

      ESP_LOGD(TAG, "Got Battery Charging=%s", vcharging ? "true" : "false");
      this->batterycharging_bsensor_->publish_state(vcharging);
    }

    this->apply_brightness_();
}

void AXP2101Component::Write1Byte( uint8_t Addr ,  uint8_t Data )
{
    this->write_byte(Addr, Data);
}

uint8_t AXP2101Component::Read8bit( uint8_t Addr )
{
    uint8_t data;
    this->read_byte(Addr, &data);
    return data;
}

uint16_t AXP2101Component::Read12Bit( uint8_t Addr)
{
    uint16_t Data = 0;
    uint8_t buf[2];
    ReadBuff(Addr,2,buf);
    Data = ((buf[0] << 4) + buf[1]); //
    return Data;
}

uint16_t AXP2101Component::Read13Bit( uint8_t Addr)
{
    uint16_t Data = 0;
    uint8_t buf[2];
    ReadBuff(Addr,2,buf);
    Data = ((buf[0] << 5) + buf[1]); //
    return Data;
}

uint16_t AXP2101Component::Read16bit( uint8_t Addr )
{
    uint32_t ReData = 0;
    uint8_t Buff[2];
    this->read_bytes(Addr, Buff, sizeof(Buff));
    for( int i = 0 ; i < sizeof(Buff) ; i++ )
    {
        ReData <<= 8;
        ReData |= Buff[i];
    }
    return ReData;
}

uint32_t AXP2101Component::Read24bit( uint8_t Addr )
{
    uint32_t ReData = 0;
    uint8_t Buff[3];
    this->read_bytes(Addr, Buff, sizeof(Buff));
    for( int i = 0 ; i < sizeof(Buff) ; i++ )
    {
        ReData <<= 8;
        ReData |= Buff[i];
    }
    return ReData;
}

uint32_t AXP2101Component::Read32bit( uint8_t Addr )
{
    uint32_t ReData = 0;
    uint8_t Buff[4];
    this->read_bytes(Addr, Buff, sizeof(Buff));
    for( int i = 0 ; i < sizeof(Buff) ; i++ )
    {
        ReData <<= 8;
        ReData |= Buff[i];
    }
    return ReData;
}

void AXP2101Component::ReadBuff( uint8_t Addr , uint8_t Size , uint8_t *Buff )
{
    this->read_bytes(Addr, Buff, Size);
}

void AXP2101Component::apply_brightness_()
{
    if (!this->pmu_ready_)
    {
        return;
    }

    switch (this->model_) {
      case AXP2101_M5CORE2:
      {
        // No PWM output on the AXP2101: dim by programming the BLDO1 voltage
        const uint16_t c_min_mv = 1800;
        const uint16_t c_max_mv = 3300;
        int16_t millivolts = -1;
        if (this->brightness_ > 0.0f)
        {
          millivolts = c_min_mv + static_cast<uint16_t>(this->brightness_ * (c_max_mv - c_min_mv));
          millivolts = (millivolts / 100) * 100;
        }

        // Light transitions call this constantly, skip unchanged settings.
        if (millivolts == this->curr_backlight_mv_)
        {
          return;
        }
        this->curr_backlight_mv_ = millivolts;

        if (millivolts < 0)
        {
            ESP_LOGD(TAG, "Backlight off");
            PMU.disableBLDO1();
            break;
        }

        ESP_LOGD(TAG, "Backlight brightness=%.0f%% -> BLDO1 %d mV", this->brightness_ * 100.0f, millivolts);
        if (!PMU.setBLDO1Voltage(millivolts))
        {
            ESP_LOGW(TAG, "Failed to set backlight voltage to %d mV", millivolts);
        }
        PMU.enableBLDO1();
        break;
      }
    }
}

bool AXP2101Component::GetBatState()
{
    if( Read8bit(0x01) & 0x20 )
        return true;
    else
        return false;
}

uint8_t AXP2101Component::GetBatData()
{
    return Read8bit(0x75);
}
//---------coulombcounter_from_here---------
//enable: void EnableCoulombcounter(void);
//disable: void DisableCOulombcounter(void);
//stop: void StopCoulombcounter(void);
//clear: void ClearCoulombcounter(void);
//get charge data: uint32_t GetCoulombchargeData(void);
//get discharge data: uint32_t GetCoulombdischargeData(void);
//get coulomb val affter calculation: float GetCoulombData(void);
//------------------------------------------
void  AXP2101Component::EnableCoulombcounter(void)
{
    Write1Byte( 0xB8 , 0x80 );
}

void  AXP2101Component::DisableCoulombcounter(void)
{
    Write1Byte( 0xB8 , 0x00 );
}

void  AXP2101Component::StopCoulombcounter(void)
{
    Write1Byte( 0xB8 , 0xC0 );
}

void  AXP2101Component::ClearCoulombcounter(void)
{
    Write1Byte( 0xB8 , 0xA0 );
}

uint32_t AXP2101Component::GetCoulombchargeData(void)
{
    return Read32bit(0xB0);
}

uint32_t AXP2101Component::GetCoulombdischargeData(void)
{
    return Read32bit(0xB4);
}

float AXP2101Component::GetCoulombData(void)
{

  uint32_t coin = 0;
  uint32_t coout = 0;

  coin = GetCoulombchargeData();
  coout = GetCoulombdischargeData();

  //c = 65536 * current_LSB * (coin - coout) / 3600 / ADC rate
  //Adc rate can be read from 84H ,change this variable if you change the ADC reate
  float ccc = 65536 * 0.5 * (coin - coout) / 3600.0 / 25.0;
  return ccc;

}
//----------coulomb_end_at_here----------

uint16_t AXP2101Component::GetVbatData(void){

    uint16_t vbat = 0;
    uint8_t buf[2];
    ReadBuff(0x78,2,buf);
    vbat = ((buf[0] << 4) + buf[1]); // V
    return vbat;
}

uint16_t AXP2101Component::GetVinData(void)
{
    uint16_t vin = 0;
    uint8_t buf[2];
    ReadBuff(0x56,2,buf);
    vin = ((buf[0] << 4) + buf[1]); // V
    return vin;
}

uint16_t AXP2101Component::GetIinData(void)
{
    uint16_t iin = 0;
    uint8_t buf[2];
    ReadBuff(0x58,2,buf);
    iin = ((buf[0] << 4) + buf[1]);
    return iin;
}

uint16_t AXP2101Component::GetVusbinData(void)
{
    uint16_t vin = 0;
    uint8_t buf[2];
    ReadBuff(0x5a,2,buf);
    vin = ((buf[0] << 4) + buf[1]); // V
    return vin;
}

uint16_t AXP2101Component::GetIusbinData(void)
{
    uint16_t iin = 0;
    uint8_t buf[2];
    ReadBuff(0x5C,2,buf);
    iin = ((buf[0] << 4) + buf[1]);
    return iin;
}

uint16_t AXP2101Component::GetIchargeData(void)
{
    uint16_t icharge = 0;
    uint8_t buf[2];
    ReadBuff(0x7A,2,buf);
    icharge = ( buf[0] << 5 ) + buf[1] ;
    return icharge;
}

uint16_t AXP2101Component::GetIdischargeData(void)
{
    uint16_t idischarge = 0;
    uint8_t buf[2];
    ReadBuff(0x7C,2,buf);
    idischarge = ( buf[0] << 5 ) + buf[1] ;
    return idischarge;
}

uint16_t AXP2101Component::GetTempData(void)
{
    uint16_t temp = 0;
    uint8_t buf[2];
    ReadBuff(0x5e,2,buf);
    temp = ((buf[0] << 4) + buf[1]);
    return temp;
}

uint32_t AXP2101Component::GetPowerbatData(void)
{
    uint32_t power = 0;
    uint8_t buf[3];
    ReadBuff(0x70,2,buf);
    power = (buf[0] << 16) + (buf[1] << 8) + buf[2];
    return power;
}

uint16_t AXP2101Component::GetVapsData(void)
{
    uint16_t vaps = 0;
    uint8_t buf[2];
    ReadBuff(0x7e,2,buf);
    vaps = ((buf[0] << 4) + buf[1]);
    return vaps;
}

void AXP2101Component::SetSleep(void)
{
    Write1Byte(0x31 , Read8bit(0x31) | ( 1 << 3)); // Power off voltag 3.0v
    Write1Byte(0x90 , Read8bit(0x90) | 0x07); // GPIO1 floating
    Write1Byte(0x82, 0x00); // Disable ADCs
    Write1Byte(0x12, Read8bit(0x12) & 0xA1); // Disable all outputs but DCDC1
}

// -- sleep
void AXP2101Component::DeepSleep(uint64_t time_in_us)
{
    SetSleep();
    esp_sleep_enable_ext0_wakeup((gpio_num_t)37, 0 /* LOW */);
    if (time_in_us > 0)
    {
        esp_sleep_enable_timer_wakeup(time_in_us);
    }
    else
    {
        esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_TIMER);
    }
    (time_in_us == 0) ? esp_deep_sleep_start() : esp_deep_sleep(time_in_us);
}

void AXP2101Component::LightSleep(uint64_t time_in_us)
{
    if (time_in_us > 0)
    {
        esp_sleep_enable_timer_wakeup(time_in_us);
    }
    else
    {
        esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_TIMER);
    }
    esp_light_sleep_start();
}

// 0 not press, 0x01 long press, 0x02 press
uint8_t AXP2101Component::GetBtnPress()
{
    uint8_t state = Read8bit(0x46);
    if(state)
    {
        Write1Byte( 0x46 , 0x03 );
    }
    return state;
}

uint8_t AXP2101Component::GetWarningLevel(void)
{
    return Read8bit(0x47) & 0x01;
}

float AXP2101Component::GetBatCurrent()
{
    float ADCLSB = 0.5;
    uint16_t CurrentIn = Read13Bit( 0x7A );
    uint16_t CurrentOut = Read13Bit( 0x7C );
    return ( CurrentIn - CurrentOut ) * ADCLSB;
}

float AXP2101Component::GetVinVoltage()
{
    float ADCLSB = 1.7 / 1000.0;
    uint16_t ReData = Read12Bit( 0x56 );
    return ReData * ADCLSB;
}

float AXP2101Component::GetVinCurrent()
{
    float ADCLSB = 0.625;
    uint16_t ReData = Read12Bit( 0x58 );
    return ReData * ADCLSB;
}

float AXP2101Component::GetVBusVoltage()
{
    float ADCLSB = 1.7 / 1000.0;
    uint16_t ReData = Read12Bit( 0x5A );
    return ReData * ADCLSB;
}

float AXP2101Component::GetVBusCurrent()
{
    float ADCLSB = 0.375;
    uint16_t ReData = Read12Bit( 0x5C );
    return ReData * ADCLSB;
}

float AXP2101Component::GetTempInAXP2101()
{
    float ADCLSB = 0.1;
    const float OFFSET_DEG_C = -144.7;
    uint16_t ReData = Read12Bit( 0x5E );
    return OFFSET_DEG_C + ReData * ADCLSB;
}

float AXP2101Component::GetBatPower()
{
    float VoltageLSB = 1.1;
    float CurrentLCS = 0.5;
    uint32_t ReData = Read24bit( 0x70 );
    return  VoltageLSB * CurrentLCS * ReData/ 1000.0;
}

float AXP2101Component::GetBatChargeCurrent()
{
    float ADCLSB = 0.5;
    uint16_t ReData = Read13Bit( 0x7A );
    return ReData * ADCLSB;
}

float AXP2101Component::GetAPSVoltage()
{
    float ADCLSB = 1.4  / 1000.0;
    uint16_t ReData = Read12Bit( 0x7E );
    return ReData * ADCLSB;
}

float AXP2101Component::GetBatCoulombInput()
{
    uint32_t ReData = Read32bit( 0xB0 );
    return ReData * 65536 * 0.5 / 3600 /25.0;
}

float AXP2101Component::GetBatCoulombOut()
{
    uint32_t ReData = Read32bit( 0xB4 );
    return ReData * 65536 * 0.5 / 3600 /25.0;
}

void AXP2101Component::SetCoulombClear()
{
    Write1Byte(0xB8,0x20);
}

void AXP2101Component::SetLDO2( bool State )
{
    uint8_t buf = Read8bit(0x12);
    if( State == true )
    {
        buf = (1<<2) | buf;
    }
    else
    {
        buf = ~(1<<2) & buf;
    }
    Write1Byte( 0x12 , buf );
}

void AXP2101Component::SetLDO3(bool State)
{
    uint8_t buf = Read8bit(0x12);
    if( State == true )
    {
        buf = (1<<3) | buf;
    }
    else
    {
        buf = ~(1<<3) & buf;
    }
    Write1Byte( 0x12 , buf );
}

void AXP2101Component::SetChargeCurrent(uint8_t current)
{
    uint8_t buf = Read8bit(0x33);
    buf = (buf & 0xf0) | (current & 0x07);
    Write1Byte(0x33, buf);
}

void AXP2101Component::PowerOff()
{
    Write1Byte(0x32, Read8bit(0x32) | 0x80);
}

void AXP2101Component::SetAdcState(bool state)
{
    Write1Byte(0x82, state ? 0xff : 0x00);
}

std::string AXP2101Component::GetStartupReason() {
  esp_reset_reason_t reset_reason = ::esp_reset_reason();
  if (reset_reason == ESP_RST_DEEPSLEEP) {
    esp_sleep_source_t wake_reason = esp_sleep_get_wakeup_cause();
    if (wake_reason == ESP_SLEEP_WAKEUP_EXT0)
      return "ESP_SLEEP_WAKEUP_EXT0";
    if (wake_reason == ESP_SLEEP_WAKEUP_EXT1)
      return "ESP_SLEEP_WAKEUP_EXT1";
    if (wake_reason == ESP_SLEEP_WAKEUP_TIMER)
      return "ESP_SLEEP_WAKEUP_TIMER";
    if (wake_reason == ESP_SLEEP_WAKEUP_TOUCHPAD)
      return "ESP_SLEEP_WAKEUP_TOUCHPAD";
    if (wake_reason == ESP_SLEEP_WAKEUP_ULP)
      return "ESP_SLEEP_WAKEUP_ULP";
    if (wake_reason == ESP_SLEEP_WAKEUP_GPIO)
      return "ESP_SLEEP_WAKEUP_GPIO";
    if (wake_reason == ESP_SLEEP_WAKEUP_UART)
      return "ESP_SLEEP_WAKEUP_UART";
    return std::string{"WAKEUP_UNKNOWN_REASON"};
  }

  if (reset_reason == ESP_RST_UNKNOWN)
    return "ESP_RST_UNKNOWN";
  if (reset_reason == ESP_RST_POWERON)
    return "ESP_RST_POWERON";
  if (reset_reason == ESP_RST_SW)
    return "ESP_RST_SW";
  if (reset_reason == ESP_RST_PANIC)
    return "ESP_RST_PANIC";
  if (reset_reason == ESP_RST_INT_WDT)
    return "ESP_RST_INT_WDT";
  if (reset_reason == ESP_RST_TASK_WDT)
    return "ESP_RST_TASK_WDT";
  if (reset_reason == ESP_RST_WDT)
    return "ESP_RST_WDT";
  if (reset_reason == ESP_RST_BROWNOUT)
    return "ESP_RST_BROWNOUT";
  if (reset_reason == ESP_RST_SDIO)
    return "ESP_RST_SDIO";
  return std::string{"RESET_UNKNOWN_REASON"};
}

}
}
