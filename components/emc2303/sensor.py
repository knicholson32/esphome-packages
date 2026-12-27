import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import sensor
from esphome.const import (
    CONF_ID,
    CONF_CHANNEL,
    UNIT_REVOLUTIONS_PER_MINUTE,
    ICON_FAN,
    STATE_CLASS_MEASUREMENT,
)

from . import emc2303_ns, EMC2303, CONF_EMC2303_ID

DEPENDENCIES = ["emc2303"]

EMC2303TachSensor = emc2303_ns.class_("EMC2303TachSensor", sensor.Sensor, cg.Component)

CONFIG_SCHEMA = sensor.sensor_schema(
    unit_of_measurement=UNIT_REVOLUTIONS_PER_MINUTE,
    icon=ICON_FAN,
    accuracy_decimals=0,
    state_class=STATE_CLASS_MEASUREMENT,
).extend(
    {
        cv.GenerateID():              cv.declare_id(EMC2303TachSensor),
        cv.Required(CONF_EMC2303_ID): cv.use_id(EMC2303),
        cv.Required(CONF_CHANNEL):    cv.int_range(min=1, max=3),
    }
)


async def to_code(config):
    parent = await cg.get_variable(config[CONF_EMC2303_ID])
    var = cg.new_Pvariable(config[CONF_ID], parent, config[CONF_CHANNEL])
    await cg.register_component(var, config)
    await sensor.register_sensor(var, config)
    cg.add(parent.register_tach_sensor(var))
