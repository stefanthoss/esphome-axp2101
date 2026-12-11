# ESPHome AXP2101 Component

AXP2101 power management support for the [M5Stack Core2 V1.1](https://docs.m5stack.com/en/core/Core2%20v1.1), based on https://github.com/martydingo/esphome-axp192 and [XPowersLib](https://github.com/lewisxhe/XPowersLib) (fetched automatically). The Core2 V1.1 has an AXP2101, the older Core2 has an AXP192.

* Battery voltage, battery level and charging state (`sensor`, `binary_sensor`)
* Switching of the PMIC power outputs — speaker enable, vibration motor, display power, … (`switch`)
* Display backlight dimming (`output`, combinable with the `light` component)

## Installation

```yaml
external_components:
  - source: github://stefanthoss/esphome-axp2101
    components: [axp2101]
```

Ready-made configurations are in [`sample-config`](sample-config): `m5core2.yaml` for the Core2 V1.1, `m5coreS3.yaml` for the CoreS3 and `m5core2-voice-assistant.yaml`, a wake word voice assistant with the Casita display of the [official examples](https://github.com/esphome/wake-word-voice-assistants). They expect `wifi_ssid`, `wifi_password` and `ap_password` in `secrets.yaml`, the voice assistant also `api_key`.

## Battery sensors

The sensor platform entry is the component instance; give it an `id` so the other platforms and lambdas can refer to it. `model` selects the register set, currently only `M5CORE2` exists.

```yaml
sensor:
  - platform: axp2101
    id: axp
    model: M5CORE2
    update_interval: 30s
    brightness: 75%      # display backlight, 0% turns it off
    battery_voltage:
      name: "Battery Voltage"
    battery_level:
      name: "Battery Level"
    battery_charging:
      name: "Battery Charging"
```

The battery percentage is the PMIC's own estimate, which calibrates itself after a full charge/discharge cycle. On the Core2 V1.1 the PMIC sits on I²C (GPIO21 = SDA, GPIO22 = SCL) at its fixed address `0x34`.

## Power rails (`switch` platform)

```yaml
switch:
  - platform: axp2101        # NS4168 amplifier
    id: speaker_amp
    name: "Speaker Enable"
    rail: ALDO3
    restore_mode: ALWAYS_ON
  - platform: axp2101        # vibration motor
    name: "Vibration Motor"
    rail: DLDO1
```

`rail` is one of `DCDC1`…`DCDC5`, `ALDO1`…`ALDO4`, `BLDO1`, `BLDO2`, `DLDO1`, `DLDO2`, `CPUSLDO` and `VRTC`; on the Core2 V1.1 `ALDO2`/`ALDO4` feed the display, `ALDO3` the amplifier, `BLDO1` the backlight, `DLDO1` the vibration motor and `VRTC` the blue LED. The optional `voltage` (in mV, valid values depend on the rail) is programmed at boot.

A switch reports the state the PMIC came up with, except for `ALDO3` and `DLDO1`, which are switched off during setup because a powered amplifier without a signal hisses. Use `restore_mode` to drive any rail to a fixed state on startup.

> **Careful:** switching off a rail that feeds the ESP32 or its peripherals (`DCDC1`, `ALDO2`/`ALDO4` on the Core2 V1.1) can make the device unresponsive until it is power cycled.

## Backlight (`output` platform)

The AXP2101 has no PWM output, so the backlight is dimmed by programming the BLDO1 regulator voltage (1.8 V – 3.3 V; brightness 0 disables the rail). Set `gamma_correct: 1.0`, otherwise the default gamma of 2.8 makes everything below ~60 % nearly dark.

```yaml
output:
  - platform: axp2101
    id: axp_backlight

light:
  - platform: monochromatic
    name: "Backlight"
    output: axp_backlight
    gamma_correct: 1.0
    restore_mode: RESTORE_DEFAULT_ON
```

The `brightness` option of the sensor platform does the same thing without a `light` entity.

## Display

The 320×240 frame buffer does not fit into internal RAM, so enable the PSRAM; the `M5CORE2` display model asks for it as well and brings the pins, the colour inversion and the size with it.

```yaml
psram:
  mode: quad
  speed: 80mhz

display:
  - platform: mipi_spi
    model: M5CORE2
    update_interval: 10s
```

## Notes

* ESPHome warns that GPIO5 and GPIO15 are strapping pins on the Core2 V1.1 and GPIO3 on the CoreS3; those are the display pins M5Stack wired, the warnings can be ignored.
* All PMIC register access goes through the ESPHome I²C device, so `address` and `i2c_id` (including multiplexed buses) are honoured.
* Only one AXP2101 per node (XPowersLib keeps a single device instance). The PMIC watchdog stays disabled and no PMIC interrupt sources are enabled.
