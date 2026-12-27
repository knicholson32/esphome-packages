#include "emc2303.h"
#include "esphome/core/log.h"

namespace esphome {
namespace emc2303 {

static const char *const TAG = "emc2303";

// ─────────────────────────────────────────────────────────────────────────────
// EMC2303 — setup / update
// ─────────────────────────────────────────────────────────────────────────────

void EMC2303::setup() {
  ESP_LOGCONFIG(TAG, "Setting up EMC2303...");

  uint8_t product_id = 0, mfr_id = 0;
  if (!emc_read(REG_PRODUCT_ID, product_id) || !emc_read(REG_MANUFACTURER_ID, mfr_id)) {
    ESP_LOGE(TAG, "I2C read failed — check wiring and address (0x%02X)", address_);
    mark_failed();
    return;
  }
  if (product_id != 0x35) {
    ESP_LOGE(TAG, "Unexpected Product ID: 0x%02X (expected 0x35)", product_id);
    mark_failed();
    return;
  }
  if (mfr_id != 0x5D) {
    ESP_LOGW(TAG, "Unexpected Manufacturer ID: 0x%02X (expected 0x5D)", mfr_id);
  }

  // DIS_TO=1: disable SMBus timeout — keeps the chip fully I2C compliant
  if (!emc_write(REG_CONFIGURATION, CFG_DIS_TO)) {
    ESP_LOGE(TAG, "Failed to write Configuration register");
    mark_failed();
    return;
  }

  for (uint8_t i = 0; i < 3; i++) {
    if (fan_outputs_[i] != nullptr)
      fan_outputs_[i]->apply_config();
  }

  ESP_LOGCONFIG(TAG, "EMC2303 ready (Product ID=0x%02X, Mfr ID=0x%02X)", product_id, mfr_id);
}

void EMC2303::update() {
  for (uint8_t i = 0; i < 3; i++) {
    if (tach_sensors_[i] == nullptr)
      continue;
    uint8_t ch = tach_sensors_[i]->channel();

    FanRange range = RPM_MIN_500;
    if (fan_outputs_[ch - 1] != nullptr)
      range = fan_outputs_[ch - 1]->get_range();

    uint16_t count = read_tach_count(ch);
    // 0xFFFF = no valid tach signal (chip reset/power-on default)
    // 0x1FFF = 13-bit counter saturated — fan spinning below the measurable
    //          floor for the configured range (stalled or stopped)
    bool stalled = (count == 0xFFFF || count == 0x1FFF);
    float rpm = stalled ? 0.0f : tach_count_to_rpm(count, range);
    // if (stalled) {
    //   ESP_LOGD(TAG, "Fan %u: no tach signal (count=0x%04X) — reporting 0 RPM", ch, count);
    // }
    tach_sensors_[i]->publish_state(rpm);
  }
}

void EMC2303::dump_config() {
  ESP_LOGCONFIG(TAG, "EMC2303 Fan Controller:");
  LOG_I2C_DEVICE(this);
  if (is_failed()) {
    ESP_LOGE(TAG, "  Device failed to initialise!");
    return;
  }
  for (uint8_t i = 0; i < 3; i++) {
    if (fan_outputs_[i]  != nullptr) ESP_LOGCONFIG(TAG, "  Fan %u output: registered",     i + 1);
    if (tach_sensors_[i] != nullptr) ESP_LOGCONFIG(TAG, "  Fan %u RPM sensor: registered", i + 1);
  }
}

// ─────────────────────────────────────────────────────────────────────────────
// I2C helpers — named emc_write / emc_read to avoid shadowing
// I2CDevice::write_register(reg, *data, len) / read_register(reg, *data, len)
// ─────────────────────────────────────────────────────────────────────────────

bool EMC2303::emc_write(uint8_t reg, uint8_t value) {
  auto err = this->write_byte(reg, value);
  if (!err) {
    ESP_LOGE(TAG, "I2C write error: reg=0x%02X val=0x%02X", reg, value);
    return false;
  }
  return true;
}

bool EMC2303::emc_read(uint8_t reg, uint8_t &value) {
  auto err = this->read_byte(reg, &value);
  if (!err) {
    ESP_LOGE(TAG, "I2C read error: reg=0x%02X", reg);
    return false;
  }
  return true;
}

// ─────────────────────────────────────────────────────────────────────────────
// Fan control
// ─────────────────────────────────────────────────────────────────────────────

bool EMC2303::set_fan_drive(uint8_t channel, uint8_t duty_255) {
  if (channel < 1 || channel > 3) return false;
  // Writing Fan Setting also disarms the power-up watchdog timer.
  // EN_ALGO is already cleared by apply_config() so no read-modify-write needed.
  return emc_write(fan_base(channel) + OFF_FAN_SETTING, duty_255);
}

bool EMC2303::set_fan_rpm(uint8_t channel, uint16_t rpm, FanRange range) {
  if (channel < 1 || channel > 3) return false;
  uint8_t base = fan_base(channel);

  if (rpm == 0) {
    // TACH Target = 0xFFFF disables the fan driver via FSC
    if (!emc_write(base + OFF_TACH_TARGET_LOW,  0xF8)) return false;
    return emc_write(base + OFF_TACH_TARGET_HIGH, 0xFF);
  }

  uint16_t count = rpm_to_tach_count(rpm, range);
  // 13-bit count packed: high = count[12:5], low = count[4:0] << 3
  uint8_t tach_high = (count >> 5) & 0xFF;
  uint8_t tach_low  = (count & 0x1F) << 3;

  // Low byte first — chip commits the new target on high byte write
  if (!emc_write(base + OFF_TACH_TARGET_LOW,  tach_low))  return false;
  if (!emc_write(base + OFF_TACH_TARGET_HIGH, tach_high)) return false;

  // Update RANGE and enable FSC algorithm
  uint8_t cfg1 = 0;
  if (!emc_read(base + OFF_FAN_CONFIG1, cfg1)) return false;
  cfg1 &= ~FC1_RANGE_MASK;
  cfg1 |= (static_cast<uint8_t>(range) << FC1_RANGE_SHIFT) & FC1_RANGE_MASK;
  cfg1 |= FC1_EN_ALGO;
  return emc_write(base + OFF_FAN_CONFIG1, cfg1);
}

uint16_t EMC2303::read_tach_count(uint8_t channel) {
  if (channel < 1 || channel > 3) return 0xFFFF;
  uint8_t base = fan_base(channel);

  // Read high byte first — this latches the low byte atomically in the chip
  uint8_t tach_high = 0xFF, tach_low = 0xF8;
  if (!emc_read(base + OFF_TACH_READING_HIGH, tach_high)) return 0xFFFF;
  if (!emc_read(base + OFF_TACH_READING_LOW,  tach_low))  return 0xFFFF;

  return ((uint16_t)tach_high << 5) | (tach_low >> 3);
}

// ─────────────────────────────────────────────────────────────────────────────
// TACH <-> RPM  (Datasheet Eq. [3]: RPM = 3,932,160 × m / COUNT)
// ─────────────────────────────────────────────────────────────────────────────

static uint8_t range_multiplier(FanRange range) {
  switch (range) {
    case RPM_MIN_500:  return 1;
    case RPM_MIN_1000: return 2;
    case RPM_MIN_2000: return 4;
    case RPM_MIN_4000: return 8;
    default:           return 2;
  }
}

float EMC2303::tach_count_to_rpm(uint16_t count, FanRange range) {
  if (count == 0 || count == 0xFFFF) return 0.0f;
  return (3932160.0f * range_multiplier(range)) / static_cast<float>(count);
}

float EMC2303::min_measurable_rpm(FanRange range) {
  // The 13-bit counter saturates at 0x1FFF (8191).
  // Any fan slower than this value cannot be measured — it reads as stalled.
  return (3932160.0f * range_multiplier(range)) / static_cast<float>(0x1FFF);
}

uint16_t EMC2303::rpm_to_tach_count(float rpm, FanRange range) {
  if (rpm <= 0.0f) return 0xFFFF;
  uint32_t count = static_cast<uint32_t>((3932160.0f * range_multiplier(range)) / rpm);
  return static_cast<uint16_t>(count > 0x1FFF ? 0x1FFF : count);
}

// ─────────────────────────────────────────────────────────────────────────────
// EMC2303FanOutput
// ─────────────────────────────────────────────────────────────────────────────

void EMC2303FanOutput::apply_config() {
  uint8_t base = 0x20 + channel_ * 0x10;

  // Fan Config 1: RANGE, EDGES, UPDATE period, EN_ALGO if RPM mode
  uint8_t cfg1 = 0;
  cfg1 |= (static_cast<uint8_t>(range_)       << FC1_RANGE_SHIFT) & FC1_RANGE_MASK;
  cfg1 |= (static_cast<uint8_t>(edges_)       << FC1_EDGES_SHIFT) & FC1_EDGES_MASK;
  cfg1 |=  static_cast<uint8_t>(update_time_) & FC1_UPDATE_MASK;
  if (use_rpm_control_) cfg1 |= FC1_EN_ALGO;
  parent_->emc_write(base + OFF_FAN_CONFIG1, cfg1);

  // Fan Config 2: GLITCH_EN=1 (noise filter on), basic derivative, 0 RPM deadband
  parent_->emc_write(base + OFF_FAN_CONFIG2, 0x28);

  // Spin-up: NOKICK=0 (kick to 100% for ¼ spin time), SPIN_LVL, SPINUP_TIME
  uint8_t spinup = 0;
  spinup |= (static_cast<uint8_t>(spin_level_) << 2) & 0x1C;
  spinup |=  static_cast<uint8_t>(spin_time_)  & 0x03;
  parent_->emc_write(base + OFF_FAN_SPINUP_CFG, spinup);

  parent_->emc_write(base + OFF_FAN_MIN_DRIVE, min_drive_);

  // Set Valid TACH Count to maximum (0xFF in register units = count 0x1FE0).
  // This lets the chip detect a stall across the full 13-bit tach range instead
  // of the conservative datasheet default (0xF5 = ~480 RPM floor at RPM_MIN_500).
  parent_->emc_write(base + OFF_VALID_TACH_COUNT, 0xFF);

  if (use_rpm_control_ && target_rpm_ > 0) {
    parent_->set_fan_rpm(channel_, target_rpm_, range_);
  } else {
    // Writing Fan Setting disarms the power-up watchdog timer
    parent_->emc_write(base + OFF_FAN_SETTING, 0x00);
  }
}

void EMC2303FanOutput::write_state(float state) {
  if (state < 0.0f) state = 0.0f;
  if (state > 1.0f) state = 1.0f;

  // state == 0.0 always means fully off regardless of mode.
  // For state > 0.0 we map the range [0.0, 1.0] onto
  // [min_measurable_rpm, target_rpm] so that even "slow" settings
  // land within the chip's measurable window and read back correctly.
  if (use_rpm_control_) {
    if (state == 0.0f) {
      parent_->set_fan_rpm(channel_, 0, range_);
    } else {
      float rpm_floor = EMC2303::min_measurable_rpm(range_);
      float rpm_ceil  = static_cast<float>(target_rpm_);
      uint16_t rpm = static_cast<uint16_t>(rpm_floor + state * (rpm_ceil - rpm_floor));
      parent_->set_fan_rpm(channel_, rpm, range_);
    }
  } else {
    // Direct PWM mode: map [0, 1] → [0, 255].
    // state == 0 → duty 0 (off); state > 0 → at least min_drive so the fan
    // always spins fast enough to be measurable when it is "on".
    if (state == 0.0f) {
      parent_->set_fan_drive(channel_, 0);
    } else {
      float duty = state * 255.0f;
      if (duty < static_cast<float>(min_drive_)) duty = static_cast<float>(min_drive_);
      parent_->set_fan_drive(channel_, static_cast<uint8_t>(duty));
    }
  }
}

}  // namespace emc2303
}  // namespace esphome
