# ESPHome AXP2101 Component

AXP2101 power management for the [M5Stack Core2 V1.1](https://docs.m5stack.com/en/core/Core2%20v1.1); the older Core2 has an AXP192 and needs the AXP192 components. A rewrite of https://github.com/martydingo/esphome-axp192 without an external library, so it builds on both the Arduino and the ESP-IDF framework. Tested with ESPHome 2026.11.

* Battery voltage, battery level and charging state (`sensor`, `binary_sensor`)
* Switching of the PMIC power outputs — speaker enable, vibration motor, display power, … (`switch`)
* Display backlight dimming (`output`, combinable with the `light` component)

## Installation

```yaml
external_components:
  - source: github://stefanthoss/esphome-axp2101
    components: [axp2101]
```

Ready-made configurations are in [`sample-config`](sample-config): `m5core2.yaml` and `m5core2-voice-assistant.yaml`, the latter a wake word voice assistant with the Casita display of the [official examples](https://github.com/esphome/wake-word-voice-assistants). They expect `wifi_ssid`, `wifi_password` and `ap_password` in `secrets.yaml`, the voice assistant also `api_key`.

## Battery sensors

The sensor platform entry is the component instance; give it an `id` so the other platforms and lambdas can refer to it. `model` selects the board defaults, currently only `M5CORE2`. On the Core2 V1.1 the PMIC sits on I²C (GPIO21 = SDA, GPIO22 = SCL) at its fixed address `0x34`.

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

`battery_level` is the PMIC's own estimate; it calibrates itself after a full charge and discharge cycle. The PMIC charge LED stays dark, the charging state is reported through `battery_charging`.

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

`rail` is one of `DCDC1`…`DCDC5`, `ALDO1`…`ALDO4`, `BLDO1`, `BLDO2`, `DLDO1`, `DLDO2`, `CPUSLDO` and `VRTC`. On the Core2 V1.1 `BLDO1` feeds the backlight (see below), `ALDO3` the audio amplifier, `DLDO1` the vibration motor and `BLDO2` the 5 V bus of Grove/PortA/PortB. The optional `voltage` (in mV, valid values depend on the rail) is programmed at boot; an invalid value is rejected while validating the configuration, which also lists the values that rail supports.

A switch reports the state the PMIC came up with, except for `ALDO3` and `DLDO1`, which are switched off during setup because a powered amplifier without a signal hisses. `DLDO1` is also set to the 500 mV M5Stack's own firmware drives the motor at; give that switch a `voltage` for a stronger buzz. Use `restore_mode` to drive any rail to a fixed state on startup.

> **Careful:** switching off a rail that feeds the ESP32 or its peripherals (`DCDC1`, `ALDO2`/`ALDO4` on the Core2 V1.1) can make the device unresponsive until it is power cycled.
>
> **Careful:** `restore_mode` is applied at every boot, so `ALWAYS_ON` on a rail that drives hardware starts it as soon as power is applied — the vibration motor (`DLDO1`) buzzes and the amplifier (`ALDO3`) hisses until something drives a signal into it.

## Backlight (`output` platform)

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

Keep `gamma_correct: 1.0`; with the default gamma of 2.8 everything below ~60 % looks dark, because the brightness is quantised into about 16 steps and 0 % switches the backlight off entirely. The `brightness` option of the sensor platform does the same without a `light` entity.

## Display

The 320×240 frame buffer does not fit into internal RAM, so enable the PSRAM; the `M5CORE2` display model needs it too and brings the pins, the colour inversion and the size with it.

```yaml
psram:
  mode: quad
  speed: 80MHz

display:
  - platform: mipi_spi
    model: M5CORE2
    update_interval: 10s
```

## Notes

* ESPHome warns that GPIO5 and GPIO15 are strapping pins; those are the display pins M5Stack wired, the warnings can be ignored.
* Like any other ESPHome I²C component, `address` and `i2c_id` are honoured, including multiplexed buses.
* The PMIC watchdog stays disabled and no PMIC interrupt sources are enabled.
