import esphome.codegen as cg
from esphome.components import switch
import esphome.config_validation as cv
from esphome.const import CONF_VOLTAGE
from esphome.types import ConfigType

from . import (
    AXP2101Component,
    CONF_AXP2101_ID,
    CONF_RAIL,
    RAILS,
    validate_rail_voltage,
)

CONFIG_SCHEMA = cv.All(
    switch.switch_schema(
        switch.ApplySwitch,
        icon="mdi:power",
        # The rail state is read back from the PMIC instead
        default_restore_mode="DISABLED",
    ).extend(
        {
            cv.GenerateID(CONF_AXP2101_ID): cv.use_id(AXP2101Component),
            cv.Required(CONF_RAIL): cv.enum(RAILS, upper=True),
            cv.Optional(CONF_VOLTAGE): cv.All(
                cv.positive_int, cv.Range(min=500, max=3700)
            ),
        }
    ),
    validate_rail_voltage,
)


async def to_code(config: ConfigType) -> None:
    hub = await cg.get_variable(config[CONF_AXP2101_ID])
    rail = RAILS[config[CONF_RAIL]]
    voltage = config.get(CONF_VOLTAGE, 0)
    await switch.sub_switches(config, parent=hub).create(
        config,
        lambda sw: hub.register_rail_switch(rail, sw, voltage),
        apply=f"set_rail_state({rail}, state)",
        publish="on_success",
    )
