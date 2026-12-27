#pragma once

#include "esphome/core/component.h"
#include "esphome/components/i2c/i2c.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/components/output/float_output.h"

namespace esphome {
namespace emc2303 {

// ─────────────────────────────────────────────────────────────────────────────
// EMC2303 Register Map  (Datasheet DS20006532A / SMSC Rev 1.3)
// ─────────────────────────────────────────────────────────────────────────────

static const uint8_t REG_CONFIGURATION     = 0x20;
static const uint8_t REG_FAN_STATUS        = 0x24;
static const uint8_t REG_FAN_STALL_STATUS  = 0x25;
static const uint8_t REG_FAN_SPIN_STATUS   = 0x26;
static const uint8_t REG_DRIVE_FAIL_STATUS = 0x27;
static const uint8_t REG_FAN_INT_ENABLE    = 0x29;
static const uint8_t REG_PWM_POLARITY_CFG  = 0x2A;
static const uint8_t REG_PWM_OUTPUT_CFG    = 0x2B;
static const uint8_t REG_PWM_BASE_FREQ     = 0x2D;

static const uint8_t OFF_FAN_SETTING       = 0x00;
static const uint8_t OFF_PWM_DIVIDE        = 0x01;
static const uint8_t OFF_FAN_CONFIG1       = 0x02;
static const uint8_t OFF_FAN_CONFIG2       = 0x03;
static const uint8_t OFF_GAIN              = 0x05;
static const uint8_t OFF_FAN_SPINUP_CFG    = 0x06;
static const uint8_t OFF_FAN_MAX_STEP      = 0x07;
static const uint8_t OFF_FAN_MIN_DRIVE     = 0x08;
static const uint8_t OFF_VALID_TACH_COUNT  = 0x09;
static const uint8_t OFF_DRIVE_FAIL_LOW    = 0x0A;
static const uint8_t OFF_DRIVE_FAIL_HIGH   = 0x0B;
static const uint8_t OFF_TACH_TARGET_LOW   = 0x0C;
static const uint8_t OFF_TACH_TARGET_HIGH  = 0x0D;
static const uint8_t OFF_TACH_READING_HIGH = 0x0E;
static const uint8_t OFF_TACH_READING_LOW  = 0x0F;

static const uint8_t REG_SOFTWARE_LOCK    = 0xEF;
static const uint8_t REG_PRODUCT_FEATURES = 0xFC;
static const uint8_t REG_PRODUCT_ID       = 0xFD;
static const uint8_t REG_MANUFACTURER_ID  = 0xFE;
static const uint8_t REG_REVISION         = 0xFF;

// Configuration register bits
static const uint8_t CFG_MASK         = (1 << 7);
static const uint8_t CFG_DIS_TO       = (1 << 6);
static const uint8_t CFG_WD_EN        = (1 << 5);
static const uint8_t CFG_DR_EXT_CLK   = (1 << 1);
static const uint8_t CFG_USE_EXT_CLK  = (1 << 0);

// Fan Configuration 1 bits
static const uint8_t FC1_EN_ALGO       = (1 << 7);
static const uint8_t FC1_RANGE_SHIFT   = 5;
static const uint8_t FC1_RANGE_MASK    = 0x60;
static const uint8_t FC1_EDGES_SHIFT   = 3;
static const uint8_t FC1_EDGES_MASK    = 0x18;
static const uint8_t FC1_UPDATE_MASK   = 0x07;

// ─────────────────────────────────────────────────────────────────────────────
// Enumerations — plain enum (not enum class) required for ESPHome codegen
// ─────────────────────────────────────────────────────────────────────────────

enum FanRange : uint8_t {
  RPM_MIN_500  = 0x00,
  RPM_MIN_1000 = 0x01,
  RPM_MIN_2000 = 0x02,
  RPM_MIN_4000 = 0x03,
};

enum TachEdges : uint8_t {
  EDGES_3 = 0x00,
  EDGES_5 = 0x01,
  EDGES_7 = 0x02,
  EDGES_9 = 0x03,
};

enum UpdateTime : uint8_t {
  MS_100  = 0x00,
  MS_200  = 0x01,
  MS_300  = 0x02,
  MS_400  = 0x03,
  MS_500  = 0x04,
  MS_800  = 0x05,
  MS_1200 = 0x06,
  MS_1600 = 0x07,
};

enum SpinLevel : uint8_t {
  PCT_30 = 0x00,
  PCT_35 = 0x01,
  PCT_40 = 0x02,
  PCT_45 = 0x03,
  PCT_50 = 0x04,
  PCT_55 = 0x05,
  PCT_60 = 0x06,
  PCT_65 = 0x07,
};

// MS_500_SPIN avoids collision with UpdateTime::MS_500 in the same namespace
enum SpinTime : uint8_t {
  MS_250      = 0x00,
  MS_500_SPIN = 0x01,
  MS_1000     = 0x02,
  MS_2000     = 0x03,
};

// ─────────────────────────────────────────────────────────────────────────────
// EMC2303FanOutput
// ─────────────────────────────────────────────────────────────────────────────
class EMC2303;

class EMC2303FanOutput : public output::FloatOutput, public Component {
 public:
  explicit EMC2303FanOutput(EMC2303 *parent, uint8_t channel) : parent_(parent), channel_(channel) {}

  void write_state(float state) override;

  void set_use_rpm_control(bool v)   { use_rpm_control_ = v; }
  void set_target_rpm(uint16_t rpm)  { target_rpm_ = rpm; }
  void set_range(FanRange r)         { range_ = r; }
  void set_edges(TachEdges e)        { edges_ = e; }
  void set_update_time(UpdateTime u) { update_time_ = u; }
  void set_spin_level(SpinLevel s)   { spin_level_ = s; }
  void set_spin_time(SpinTime t)     { spin_time_ = t; }
  void set_min_drive(uint8_t v)      { min_drive_ = v; }

  void apply_config();

  uint8_t  channel()   const { return channel_; }
  FanRange get_range() const { return range_; }

 protected:
  EMC2303   *parent_;
  uint8_t    channel_;

  bool       use_rpm_control_{false};
  uint16_t   target_rpm_{0};
  FanRange   range_{RPM_MIN_500};
  TachEdges  edges_{EDGES_5};
  UpdateTime update_time_{MS_400};
  SpinLevel  spin_level_{PCT_60};
  SpinTime   spin_time_{MS_500_SPIN};
  uint8_t    min_drive_{0x66};
};

// ─────────────────────────────────────────────────────────────────────────────
// EMC2303TachSensor
// ─────────────────────────────────────────────────────────────────────────────
class EMC2303TachSensor : public sensor::Sensor, public Component {
 public:
  explicit EMC2303TachSensor(EMC2303 *parent, uint8_t channel) : parent_(parent), channel_(channel) {}

  uint8_t channel() const { return channel_; }

 protected:
  EMC2303 *parent_;
  uint8_t  channel_;
};

// ─────────────────────────────────────────────────────────────────────────────
// EMC2303 hub
// ─────────────────────────────────────────────────────────────────────────────
class EMC2303 : public PollingComponent, public i2c::I2CDevice {
 public:
  void setup() override;
  void update() override;
  void dump_config() override;
  float get_setup_priority() const override { return setup_priority::HARDWARE; }

  void register_fan_output(EMC2303FanOutput *output)   { fan_outputs_[output->channel() - 1] = output; }
  void register_tach_sensor(EMC2303TachSensor *sensor) { tach_sensors_[sensor->channel() - 1] = sensor; }

  // Prefixed with emc_ to avoid shadowing I2CDevice::write_register / read_register
  bool     emc_write(uint8_t reg, uint8_t value);
  bool     emc_read(uint8_t reg, uint8_t &value);

  bool     set_fan_drive(uint8_t channel, uint8_t duty_255);
  bool     set_fan_rpm(uint8_t channel, uint16_t rpm, FanRange range = RPM_MIN_500);
  uint16_t read_tach_count(uint8_t channel);

  static float    tach_count_to_rpm(uint16_t count, FanRange range);
  static float    min_measurable_rpm(FanRange range);
  static uint16_t rpm_to_tach_count(float rpm, FanRange range);

 protected:
  EMC2303FanOutput  *fan_outputs_[3]{nullptr, nullptr, nullptr};
  EMC2303TachSensor *tach_sensors_[3]{nullptr, nullptr, nullptr};

  // Fan 1 → 0x30, Fan 2 → 0x40, Fan 3 → 0x50
  static uint8_t fan_base(uint8_t channel) { return 0x20 + channel * 0x10; }
};

}  // namespace emc2303
}  // namespace esphome
