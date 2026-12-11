import esphome.codegen as cg
from esphome.components import output
import esphome.config_validation as cv
from esphome.const import CONF_ID
from esphome.types import ConfigType

from . import AXP2101Component, CONF_AXP2101_ID

CONFIG_SCHEMA = output.FLOAT_OUTPUT_SCHEMA.extend(
    {
        cv.Required(CONF_ID): cv.declare_id(output.ApplyFloatOutput),
        cv.GenerateID(CONF_AXP2101_ID): cv.use_id(AXP2101Component),
    }
)


async def to_code(config: ConfigType) -> None:
    hub = await cg.get_variable(config[CONF_AXP2101_ID])
    await output.sub_float_outputs(config, parent=hub).create(
        config, None, apply="set_brightness(state)"
    )
