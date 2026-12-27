import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import output
from esphome.const import CONF_ID, CONF_CHANNEL

from . import (
    emc2303_ns, EMC2303,
    FAN_RANGE_OPTIONS, TACH_EDGES_OPTIONS, UPDATE_TIME_OPTIONS,
    SPIN_LEVEL_OPTIONS, SPIN_TIME_OPTIONS,
    CONF_EMC2303_ID, CONF_USE_RPM_CONTROL, CONF_TARGET_RPM,
    CONF_RANGE, CONF_EDGES, CONF_UPDATE_TIME,
    CONF_SPIN_LEVEL, CONF_SPIN_TIME, CONF_MIN_DRIVE,
)

DEPENDENCIES = ["emc2303"]

EMC2303FanOutput = emc2303_ns.class_("EMC2303FanOutput", output.FloatOutput, cg.Component)

CONFIG_SCHEMA = output.FLOAT_OUTPUT_SCHEMA.extend(
    {
        cv.GenerateID():                                      cv.declare_id(EMC2303FanOutput),
        cv.Required(CONF_EMC2303_ID):                         cv.use_id(EMC2303),
        cv.Required(CONF_CHANNEL):                            cv.int_range(min=1, max=3),
        cv.Optional(CONF_USE_RPM_CONTROL, default=False):     cv.boolean,
        cv.Optional(CONF_TARGET_RPM,      default=0):         cv.uint16_t,
        cv.Optional(CONF_RANGE,           default="RPM_MIN_500" ): cv.enum(FAN_RANGE_OPTIONS, upper=True),
        cv.Optional(CONF_EDGES,           default="EDGES_5"):      cv.enum(TACH_EDGES_OPTIONS, upper=True),
        cv.Optional(CONF_UPDATE_TIME,     default="MS_400"):       cv.enum(UPDATE_TIME_OPTIONS, upper=True),
        cv.Optional(CONF_SPIN_LEVEL,      default="PCT_60"):       cv.enum(SPIN_LEVEL_OPTIONS, upper=True),
        cv.Optional(CONF_SPIN_TIME,       default="MS_500"):       cv.enum(SPIN_TIME_OPTIONS, upper=True),
        cv.Optional(CONF_MIN_DRIVE,       default=40):             cv.int_range(min=0, max=100),
    }
)


async def to_code(config):
    parent = await cg.get_variable(config[CONF_EMC2303_ID])
    var = cg.new_Pvariable(config[CONF_ID], parent, config[CONF_CHANNEL])
    await cg.register_component(var, config)
    await output.register_output(var, config)

    cg.add(var.set_use_rpm_control(config[CONF_USE_RPM_CONTROL]))
    cg.add(var.set_target_rpm(config[CONF_TARGET_RPM]))
    cg.add(var.set_range(config[CONF_RANGE]))
    cg.add(var.set_edges(config[CONF_EDGES]))
    cg.add(var.set_update_time(config[CONF_UPDATE_TIME]))
    cg.add(var.set_spin_level(config[CONF_SPIN_LEVEL]))
    cg.add(var.set_spin_time(config[CONF_SPIN_TIME]))
    cg.add(var.set_min_drive(int(config[CONF_MIN_DRIVE] * 255 / 100)))
    cg.add(parent.register_fan_output(var))
