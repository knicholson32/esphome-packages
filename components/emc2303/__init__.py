import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import i2c
from esphome.const import CONF_ID, CONF_UPDATE_INTERVAL

CODEOWNERS = ["@knicholson32"]
DEPENDENCIES = ["i2c"]
AUTO_LOAD = ["sensor", "output"]

# ── C++ namespace ─────────────────────────────────────────────────────────────
emc2303_ns = cg.esphome_ns.namespace("emc2303")
EMC2303 = emc2303_ns.class_("EMC2303", cg.PollingComponent, i2c.I2CDevice)

# ── Enum bindings (imported by the platform files) ────────────────────────────
# NOTE: plain emc2303_ns.enum() (not enum_class) so codegen emits
#       emc2303::RPM_MIN_1000 rather than emc2303::FanRange::RPM_MIN_1000,
#       matching plain C++ `enum` (not `enum class`).
FanRange = emc2303_ns.enum("FanRange")
FAN_RANGE_OPTIONS = {
    "RPM_MIN_500":  FanRange.RPM_MIN_500,
    "RPM_MIN_1000": FanRange.RPM_MIN_1000,
    "RPM_MIN_2000": FanRange.RPM_MIN_2000,
    "RPM_MIN_4000": FanRange.RPM_MIN_4000,
}

TachEdges = emc2303_ns.enum("TachEdges")
TACH_EDGES_OPTIONS = {
    "EDGES_3": TachEdges.EDGES_3,
    "EDGES_5": TachEdges.EDGES_5,
    "EDGES_7": TachEdges.EDGES_7,
    "EDGES_9": TachEdges.EDGES_9,
}

UpdateTime = emc2303_ns.enum("UpdateTime")
UPDATE_TIME_OPTIONS = {
    "MS_100":  UpdateTime.MS_100,
    "MS_200":  UpdateTime.MS_200,
    "MS_300":  UpdateTime.MS_300,
    "MS_400":  UpdateTime.MS_400,
    "MS_500":  UpdateTime.MS_500,
    "MS_800":  UpdateTime.MS_800,
    "MS_1200": UpdateTime.MS_1200,
    "MS_1600": UpdateTime.MS_1600,
}

SpinLevel = emc2303_ns.enum("SpinLevel")
SPIN_LEVEL_OPTIONS = {
    "PCT_30": SpinLevel.PCT_30,
    "PCT_35": SpinLevel.PCT_35,
    "PCT_40": SpinLevel.PCT_40,
    "PCT_45": SpinLevel.PCT_45,
    "PCT_50": SpinLevel.PCT_50,
    "PCT_55": SpinLevel.PCT_55,
    "PCT_60": SpinLevel.PCT_60,
    "PCT_65": SpinLevel.PCT_65,
}

SpinTime = emc2303_ns.enum("SpinTime")
SPIN_TIME_OPTIONS = {
    "MS_250":  SpinTime.MS_250,
    "MS_500":  SpinTime.MS_500_SPIN,
    "MS_1000": SpinTime.MS_1000,
    "MS_2000": SpinTime.MS_2000,
}

# ── Shared config key names ───────────────────────────────────────────────────
CONF_EMC2303_ID      = "emc2303_id"
CONF_USE_RPM_CONTROL = "use_rpm_control"
CONF_TARGET_RPM      = "target_rpm"
CONF_RANGE           = "range"
CONF_EDGES           = "edges"
CONF_UPDATE_TIME     = "update_time"
CONF_SPIN_LEVEL      = "spin_level"
CONF_SPIN_TIME       = "spin_time"
CONF_MIN_DRIVE       = "min_drive"

# ── Hub schema ────────────────────────────────────────────────────────────────
CONFIG_SCHEMA = (
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(EMC2303),
            cv.Optional(CONF_UPDATE_INTERVAL, default="2s"): cv.update_interval,
        }
    )
    .extend(cv.COMPONENT_SCHEMA)
    .extend(i2c.i2c_device_schema(default_address=0x2C))
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await i2c.register_i2c_device(var, config)
    # CONF_UPDATE_INTERVAL is handled automatically by register_component,
    # which calls set_update_interval() — no manual call needed here.
