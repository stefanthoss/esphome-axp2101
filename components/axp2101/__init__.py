import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import i2c
from esphome.const import CONF_VOLTAGE

CODEOWNERS = ["@stefanthoss"]
DOMAIN = "axp2101"

CONF_AXP2101_ID = "axp2101_id"
CONF_RAIL = "rail"

axp2101_ns = cg.esphome_ns.namespace("axp2101")

AXP2101Component = axp2101_ns.class_(
    "AXP2101Component", cg.PollingComponent, i2c.I2CDevice
)

AXP2101Model = axp2101_ns.enum("AXP2101Model")

MODELS = {
    "M5CORE2": AXP2101Model.AXP2101_M5CORE2,
}

AXP2101_MODEL = cv.enum(MODELS, upper=True, space="_")

AXP2101Rail = axp2101_ns.enum("AXP2101Rail")

RAILS = {
    "DCDC1": AXP2101Rail.AXP2101_RAIL_DCDC1,
    "DCDC2": AXP2101Rail.AXP2101_RAIL_DCDC2,
    "DCDC3": AXP2101Rail.AXP2101_RAIL_DCDC3,
    "DCDC4": AXP2101Rail.AXP2101_RAIL_DCDC4,
    "DCDC5": AXP2101Rail.AXP2101_RAIL_DCDC5,
    "ALDO1": AXP2101Rail.AXP2101_RAIL_ALDO1,
    "ALDO2": AXP2101Rail.AXP2101_RAIL_ALDO2,
    "ALDO3": AXP2101Rail.AXP2101_RAIL_ALDO3,
    "ALDO4": AXP2101Rail.AXP2101_RAIL_ALDO4,
    "BLDO1": AXP2101Rail.AXP2101_RAIL_BLDO1,
    "BLDO2": AXP2101Rail.AXP2101_RAIL_BLDO2,
    "DLDO1": AXP2101Rail.AXP2101_RAIL_DLDO1,
    "DLDO2": AXP2101Rail.AXP2101_RAIL_DLDO2,
    "CPUSLDO": AXP2101Rail.AXP2101_RAIL_CPUSLDO,
    "VRTC": AXP2101Rail.AXP2101_RAIL_VRTC,
}

# Programmable output voltage per rail as (min_mV, max_mV, step_mV)
RAIL_VOLTAGE_RANGES = {
    "DCDC1": [(1500, 3400, 100)],
    "DCDC2": [(500, 1200, 10), (1220, 1540, 20)],
    "DCDC3": [(500, 1200, 10), (1220, 1540, 20), (1600, 3400, 100)],
    "DCDC4": [(500, 1200, 10), (1220, 1840, 20)],
    "DCDC5": [(1200, 1200, 1), (1400, 3700, 100)],
    "ALDO1": [(500, 3500, 100)],
    "ALDO2": [(500, 3500, 100)],
    "ALDO3": [(500, 3500, 100)],
    "ALDO4": [(500, 3500, 100)],
    "BLDO1": [(500, 3500, 100)],
    "BLDO2": [(500, 3500, 100)],
    "DLDO1": [(500, 3400, 100)],
    "DLDO2": [(500, 3400, 100)],
    "CPUSLDO": [(500, 1400, 50)],
    "VRTC": [(2600, 3300, 100)],
}


def validate_rail_voltage(config):
    """Validate the optional ``voltage`` against the chosen rail's range."""
    millivolts = config.get(CONF_VOLTAGE)
    if millivolts is None:
        return config

    rail = config[CONF_RAIL]
    ranges = RAIL_VOLTAGE_RANGES[rail]
    for low, high, step in ranges:
        if low <= millivolts <= high and (millivolts - low) % step == 0:
            return config

    valid = ", ".join(
        f"{low}-{high} mV in {step} mV steps" for low, high, step in ranges
    )
    raise cv.Invalid(
        f"{millivolts} mV cannot be set on {rail}; supported: {valid}",
        path=[CONF_VOLTAGE],
    )
