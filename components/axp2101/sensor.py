import esphome.codegen as cg
from esphome.components import binary_sensor, i2c, sensor
import esphome.config_validation as cv
from esphome.const import (
    CONF_BATTERY_LEVEL,
    CONF_BATTERY_VOLTAGE,
    CONF_BRIGHTNESS,
    CONF_MODEL,
    DEVICE_CLASS_BATTERY,
    DEVICE_CLASS_BATTERY_CHARGING,
    DEVICE_CLASS_VOLTAGE,
    ENTITY_CATEGORY_DIAGNOSTIC,
    STATE_CLASS_MEASUREMENT,
    UNIT_PERCENT,
    UNIT_VOLT,
)
from esphome.core import CORE
from esphome.types import ConfigType

from . import AXP2101Component, AXP2101_MODEL

DEPENDENCIES = ["i2c"]
AUTO_LOAD = ["binary_sensor"]

CONF_BATTERY_CHARGING = "battery_charging"

CONFIG_SCHEMA = (
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(AXP2101Component),
            cv.Required(CONF_MODEL): AXP2101_MODEL,
            cv.Optional(CONF_BATTERY_VOLTAGE): sensor.sensor_schema(
                device_class=DEVICE_CLASS_VOLTAGE,
                unit_of_measurement=UNIT_VOLT,
                accuracy_decimals=3,
                state_class=STATE_CLASS_MEASUREMENT,
                entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
            ),
            cv.Optional(CONF_BATTERY_LEVEL): sensor.sensor_schema(
                device_class=DEVICE_CLASS_BATTERY,
                unit_of_measurement=UNIT_PERCENT,
                accuracy_decimals=0,
                state_class=STATE_CLASS_MEASUREMENT,
            ),
            cv.Optional(CONF_BATTERY_CHARGING): binary_sensor.binary_sensor_schema(
                device_class=DEVICE_CLASS_BATTERY_CHARGING,
            ),
            cv.Optional(CONF_BRIGHTNESS, default=1.0): cv.percentage,
        }
    )
    .extend(cv.polling_component_schema("60s"))
    .extend(i2c.i2c_device_schema(0x34))
)


async def to_code(config: ConfigType) -> None:
    var = await i2c.new_i2c_component(config)

    cg.add_library("XPowersLib", "^0.3.3")
    if CORE.using_arduino:
        # XPowersLib includes <Wire.h>
        cg.add_library("Wire", None)

    cg.add(var.set_model(config[CONF_MODEL]))
    cg.add(var.set_brightness(config[CONF_BRIGHTNESS]))

    sensors = sensor.sub_sensors(config)
    await sensors(CONF_BATTERY_VOLTAGE, var.set_batteryvoltage_sensor)
    await sensors(CONF_BATTERY_LEVEL, var.set_batterylevel_sensor)

    binary_sensors = binary_sensor.sub_binary_sensors(config)
    await binary_sensors(CONF_BATTERY_CHARGING, var.set_batterycharging_bsensor)
