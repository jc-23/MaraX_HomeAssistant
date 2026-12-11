// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 JC-23
#pragma once

#include "bitmaps.h"
#include "esphome/components/binary_sensor/binary_sensor.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/components/text_sensor/text_sensor.h"
#include "esphome/components/uart/uart.h"
#include "esphome/core/component.h"
#include "esphome/core/log.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <string>

namespace esphome {
namespace marax {

static const char *const TAG = "marax";
static const uint32_t SENSOR_PUBLISH_INTERVAL_MS = 5000;

// Glyphs from the classic Adafruit GFX 5x7 bitmap font. Keeping only the
// characters used by the display avoids TrueType rasterization and makes
// integer-scaled text as crisp as the original firmware.
inline const uint8_t *classic_glyph(char value) {
  static const uint8_t blank[5] = {0, 0, 0, 0, 0};
  static const uint8_t digits[10][5] = {
      {0x3E, 0x51, 0x49, 0x45, 0x3E}, {0x00, 0x42, 0x7F, 0x40, 0x00},
      {0x72, 0x49, 0x49, 0x49, 0x46}, {0x21, 0x41, 0x49, 0x4D, 0x33},
      {0x18, 0x14, 0x12, 0x7F, 0x10}, {0x27, 0x45, 0x45, 0x45, 0x39},
      {0x3C, 0x4A, 0x49, 0x49, 0x31}, {0x41, 0x21, 0x11, 0x09, 0x07},
      {0x36, 0x49, 0x49, 0x49, 0x36}, {0x46, 0x49, 0x49, 0x29, 0x1E},
  };
  if (value >= '0' && value <= '9')
    return digits[value - '0'];

  static const uint8_t colon[5] = {0x00, 0x00, 0x14, 0x00, 0x00};
  static const uint8_t upper_a[5] = {0x7C, 0x12, 0x11, 0x12, 0x7C};
  static const uint8_t upper_c[5] = {0x3E, 0x41, 0x41, 0x41, 0x22};
  static const uint8_t upper_d[5] = {0x7F, 0x41, 0x41, 0x41, 0x3E};
  static const uint8_t upper_f[5] = {0x7F, 0x09, 0x09, 0x09, 0x01};
  static const uint8_t upper_h[5] = {0x7F, 0x08, 0x08, 0x08, 0x7F};
  static const uint8_t upper_i[5] = {0x00, 0x41, 0x7F, 0x41, 0x00};
  static const uint8_t upper_k[5] = {0x7F, 0x08, 0x14, 0x22, 0x41};
  static const uint8_t upper_m[5] = {0x7F, 0x02, 0x1C, 0x02, 0x7F};
  static const uint8_t upper_o[5] = {0x3E, 0x41, 0x41, 0x41, 0x3E};
  static const uint8_t upper_p[5] = {0x7F, 0x09, 0x09, 0x09, 0x06};
  static const uint8_t upper_s[5] = {0x26, 0x49, 0x49, 0x49, 0x32};
  static const uint8_t upper_t[5] = {0x03, 0x01, 0x7F, 0x01, 0x03};
  static const uint8_t upper_w[5] = {0x3F, 0x40, 0x38, 0x40, 0x3F};
  static const uint8_t upper_x[5] = {0x63, 0x14, 0x08, 0x14, 0x63};
  static const uint8_t lower_a[5] = {0x20, 0x54, 0x54, 0x78, 0x40};
  static const uint8_t lower_e[5] = {0x38, 0x54, 0x54, 0x54, 0x18};
  static const uint8_t lower_f[5] = {0x00, 0x08, 0x7E, 0x09, 0x02};
  static const uint8_t lower_h[5] = {0x7F, 0x08, 0x04, 0x04, 0x78};
  static const uint8_t lower_i[5] = {0x00, 0x44, 0x7D, 0x40, 0x00};
  static const uint8_t lower_m[5] = {0x7C, 0x04, 0x78, 0x04, 0x78};
  static const uint8_t lower_o[5] = {0x38, 0x44, 0x44, 0x44, 0x38};
  static const uint8_t lower_p[5] = {0xFC, 0x18, 0x24, 0x24, 0x18};
  static const uint8_t lower_r[5] = {0x7C, 0x08, 0x04, 0x04, 0x08};
  static const uint8_t lower_t[5] = {0x04, 0x04, 0x3F, 0x44, 0x24};
  static const uint8_t lower_u[5] = {0x3C, 0x40, 0x40, 0x20, 0x7C};

  switch (value) {
    case ':': return colon;
    case 'A': return upper_a;
    case 'C': return upper_c;
    case 'D': return upper_d;
    case 'F': return upper_f;
    case 'H': return upper_h;
    case 'I': return upper_i;
    case 'K': return upper_k;
    case 'M': return upper_m;
    case 'O': return upper_o;
    case 'P': return upper_p;
    case 'S': return upper_s;
    case 'T': return upper_t;
    case 'W': return upper_w;
    case 'X': return upper_x;
    case 'a': return lower_a;
    case 'e': return lower_e;
    case 'f': return lower_f;
    case 'h': return lower_h;
    case 'i': return lower_i;
    case 'm': return lower_m;
    case 'o': return lower_o;
    case 'p': return lower_p;
    case 'r': return lower_r;
    case 't': return lower_t;
    case 'u': return lower_u;
    default: return blank;
  }
}

class MaraXComponent : public Component, public uart::UARTDevice {
 public:
  void set_firmware_sensor(text_sensor::TextSensor *s) { firmware_sensor_ = s; }
  void set_mode_sensor(text_sensor::TextSensor *s) { mode_sensor_ = s; }
  void set_steam_sensor(sensor::Sensor *s) { steam_sensor_ = s; }
  void set_target_steam_sensor(sensor::Sensor *s) { target_steam_sensor_ = s; }
  void set_hx_sensor(sensor::Sensor *s) { hx_sensor_ = s; }
  void set_boost_sensor(sensor::Sensor *s) { boost_sensor_ = s; }
  void set_heating_sensor(binary_sensor::BinarySensor *s) { heating_sensor_ = s; }
  void set_pump_sensor(binary_sensor::BinarySensor *s) { pump_sensor_ = s; }
  void set_shot_count_sensor(sensor::Sensor *s) { shot_count_sensor_ = s; }

  void setup() override {
    const uint32_t now = millis();
    last_rx_ms_ = now;
    last_valid_frame_ms_ = now;
    last_uptime_ms_ = now;
    shot_count_sensor_->publish_state(0);
    pump_sensor_->publish_state(false);
  }

  void loop() override {
    update_uptime_(millis());
    read_uart_();
    update_shot_timer_();

    // Read the time only after read_uart_(): it stores millis() in
    // last_rx_ms_ and last_valid_frame_ms_. An earlier `now` would be older
    // than those timestamps, and the unsigned subtraction below would wrap
    // to ~4e9, i.e. a false timeout in the middle of a frame.
    const uint32_t now = millis();
    if (now - last_rx_ms_ > SERIAL_IDLE_TIMEOUT_MS) {
      frame_.clear();
      frame_overflow_ = false;
    }
    // The machine is considered unavailable when it stops sending or when
    // only corrupted frames arrive.
    if (data_available_ &&
        (now - last_rx_ms_ > SERIAL_IDLE_TIMEOUT_MS ||
         now - last_valid_frame_ms_ > VALID_FRAME_TIMEOUT_MS))
      mark_data_unavailable_();
  }

  void set_reed_state(bool state) {
    reed_state_ = state;
    if (state) {
      pump_off_since_ms_ = 0;
      set_pump_state_(true, millis());
    } else if (pump_state_ && pump_off_since_ms_ == 0) {
      // Never use 0 as a timestamp: it marks "no pump-off pending".
      pump_off_since_ms_ = std::max<uint32_t>(1, millis());
    }
  }

  bool has_data() const { return data_available_; }
  bool pump_running() const { return pump_state_; }
  bool heating() const { return heating_; }
  int steam_temperature() const { return steam_temperature_; }
  int hx_temperature() const { return hx_temperature_; }
  int shot_seconds() const { return shot_seconds_; }
  char mode() const { return mode_; }
  // 64-bit uptime that does not wrap after 49.7 days like millis().
  uint64_t uptime_ms() const {
    return (static_cast<uint64_t>(uptime_wraps_) << 32) | last_uptime_ms_;
  }

 protected:
  static constexpr uint32_t SERIAL_IDLE_TIMEOUT_MS = 1000;
  static constexpr uint32_t VALID_FRAME_TIMEOUT_MS = 3000;
  static constexpr uint32_t PUMP_OFF_DEBOUNCE_MS = 700;
  static constexpr uint32_t SHOT_HOLD_MS = 4000;
  static constexpr uint32_t SHOT_COUNT_MIN_MS = 20000;
  static constexpr int SHOT_MAX_SECONDS = 99;
  static constexpr int MAX_TEMPERATURE = 200;
  static constexpr size_t MAX_FIRMWARE_LENGTH = 8;

  void update_uptime_(uint32_t now) {
    if (now < last_uptime_ms_)
      ++uptime_wraps_;
    last_uptime_ms_ = now;
  }

  void read_uart_() {
    while (available()) {
      uint8_t byte;
      if (!read_byte(&byte))
        break;
      const char value = static_cast<char>(byte);
      last_rx_ms_ = millis();

      if (value == '\r')
        continue;
      if (value == '\n') {
        if (!frame_overflow_ && !frame_.empty())
          parse_frame_(frame_);
        frame_.clear();
        frame_overflow_ = false;
        continue;
      }
      if (frame_overflow_)
        continue;
      if (frame_.size() < 31)
        frame_.push_back(value);
      else {
        frame_.clear();
        frame_overflow_ = true;
        ESP_LOGW(TAG, "Serial frame too long; discarded");
      }
    }
  }

  // Parses a field consisting only of decimal digits. Rejects empty fields,
  // signs, spaces and values above max_value.
  static bool parse_number_(const std::string &field, int max_value,
                            int *result) {
    if (field.empty() || field.size() > 5)
      return false;
    int value = 0;
    for (const char c : field) {
      if (c < '0' || c > '9')
        return false;
      value = value * 10 + (c - '0');
    }
    if (value > max_value)
      return false;
    *result = value;
    return true;
  }

  static bool valid_firmware_(const std::string &firmware) {
    if (firmware.empty() || firmware.size() > MAX_FIRMWARE_LENGTH)
      return false;
    for (const char c : firmware) {
      const bool ok = (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') ||
                      (c >= 'a' && c <= 'z') || c == '.';
      if (!ok)
        return false;
    }
    return true;
  }

  void parse_frame_(const std::string &frame) {
    std::string fields[7];
    size_t start = 0;
    int count = 0;
    while (true) {
      if (count == 7) {
        // More than seven fields: corrupted frame.
        ESP_LOGW(TAG, "Invalid MaraX frame (too many fields): %s",
                 frame.c_str());
        return;
      }
      const size_t comma = frame.find(',', start);
      fields[count++] = frame.substr(start, comma - start);
      if (comma == std::string::npos)
        break;
      start = comma + 1;
    }

    // Serial bit errors and frames joined mid-line must not reach Home
    // Assistant as plausible-looking values, so every field is checked.
    int steam = 0, target = 0, hx = 0, boost = 0, heating = 0, pump = 0;
    const bool valid =
        count >= 6 && fields[0].size() >= 2 &&
        (fields[0][0] == 'C' || fields[0][0] == 'V') &&
        valid_firmware_(fields[0].substr(1)) &&
        parse_number_(fields[1], MAX_TEMPERATURE, &steam) &&
        parse_number_(fields[2], MAX_TEMPERATURE, &target) &&
        parse_number_(fields[3], MAX_TEMPERATURE, &hx) &&
        parse_number_(fields[4], 9999, &boost) &&
        parse_number_(fields[5], 1, &heating) &&
        (count == 6 || parse_number_(fields[6], 1, &pump));
    if (!valid) {
      ESP_LOGW(TAG, "Invalid MaraX frame: %s", frame.c_str());
      return;
    }

    mode_ = fields[0][0];
    firmware_ = fields[0].substr(1);
    steam_temperature_ = steam;
    target_steam_temperature_ = target;
    hx_temperature_ = hx;
    boost_countdown_ = boost;
    const bool previous_heating = heating_;
    heating_ = heating == 1;
    data_available_ = true;

    const uint32_t now = millis();
    last_valid_frame_ms_ = now;

    // Firmware and mode rarely change: publish only on change. The API sends
    // the current state to Home Assistant again after a reconnect.
    if (!firmware_sensor_->has_state() || firmware_sensor_->state != firmware_)
      firmware_sensor_->publish_state(firmware_);
    const std::string mode(1, mode_);
    if (!mode_sensor_->has_state() || mode_sensor_->state != mode)
      mode_sensor_->publish_state(mode);

    if (!has_published_data_ ||
        now - last_data_publish_ms_ >= SENSOR_PUBLISH_INTERVAL_MS) {
      steam_sensor_->publish_state(steam_temperature_);
      target_steam_sensor_->publish_state(target_steam_temperature_);
      hx_sensor_->publish_state(hx_temperature_);
      boost_sensor_->publish_state(boost_countdown_);
      heating_sensor_->publish_state(heating_);
      last_data_publish_ms_ = now;
      has_published_data_ = true;
    } else if (heating_ != previous_heating) {
      // Heating transitions are useful for automations and should not wait
      // for the regular telemetry interval.
      heating_sensor_->publish_state(heating_);
    }
  }

  void mark_data_unavailable_() {
    ESP_LOGI(TAG, "No valid MaraX data; machine off or disconnected");
    data_available_ = false;
    has_published_data_ = false;
    heating_ = false;
    // Make stale readings show as unknown in Home Assistant instead of
    // keeping the last temperature of a machine that is cooling down.
    steam_sensor_->publish_state(NAN);
    target_steam_sensor_->publish_state(NAN);
    hx_sensor_->publish_state(NAN);
    boost_sensor_->publish_state(NAN);
    heating_sensor_->publish_state(false);
  }

  // at_ms is the moment the pump really changed state; for pump-off it is
  // the start of the debounce window, not the end.
  void set_pump_state_(bool state, uint32_t at_ms) {
    if (pump_state_ == state)
      return;
    pump_state_ = state;
    pump_sensor_->publish_state(state);

    if (state) {
      shot_running_ = true;
      shot_seconds_ = 0;
      shot_started_ms_ = at_ms;
      shot_stopped_ms_ = 0;
      ESP_LOGI(TAG, "Pump on");
    } else {
      const uint32_t duration_ms = at_ms - shot_started_ms_;
      shot_seconds_ = std::min<int>(SHOT_MAX_SECONDS, duration_ms / 1000);
      if (shot_running_ && duration_ms >= SHOT_COUNT_MIN_MS) {
        ++shot_count_;
        shot_count_sensor_->publish_state(shot_count_);
      }
      shot_running_ = false;
      shot_stopped_ms_ = std::max<uint32_t>(1, millis());
      ESP_LOGI(TAG, "Pump off after %u ms",
               static_cast<unsigned int>(duration_ms));
    }
  }

  void update_shot_timer_() {
    const uint32_t now = millis();
    if (!reed_state_ && pump_state_ && pump_off_since_ms_ != 0 &&
        now - pump_off_since_ms_ >= PUMP_OFF_DEBOUNCE_MS) {
      const uint32_t off_ms = pump_off_since_ms_;
      pump_off_since_ms_ = 0;
      set_pump_state_(false, off_ms);
      // set_pump_state_() just stored a fresh millis() in shot_stopped_ms_,
      // which can be newer than `now`; the hold check below would wrap and
      // clear the shot time at once. Start the hold on the next loop.
      return;
    }
    if (shot_running_) {
      // While a pump-off is being debounced, freeze the timer at the moment
      // the contact opened, so the debounce does not lengthen the shot.
      const uint32_t end = pump_off_since_ms_ != 0 ? pump_off_since_ms_ : now;
      shot_seconds_ =
          std::min<int>(SHOT_MAX_SECONDS, (end - shot_started_ms_) / 1000);
    } else if (shot_stopped_ms_ != 0 && now - shot_stopped_ms_ >= SHOT_HOLD_MS) {
      shot_stopped_ms_ = 0;
      shot_seconds_ = 0;
    }
  }

  text_sensor::TextSensor *firmware_sensor_{};
  text_sensor::TextSensor *mode_sensor_{};
  sensor::Sensor *steam_sensor_{};
  sensor::Sensor *target_steam_sensor_{};
  sensor::Sensor *hx_sensor_{};
  sensor::Sensor *boost_sensor_{};
  binary_sensor::BinarySensor *heating_sensor_{};
  binary_sensor::BinarySensor *pump_sensor_{};
  sensor::Sensor *shot_count_sensor_{};

  std::string frame_;
  std::string firmware_;
  bool frame_overflow_{false};
  bool data_available_{false};
  bool reed_state_{false};
  bool pump_state_{false};
  bool shot_running_{false};
  bool heating_{false};
  bool has_published_data_{false};
  char mode_{'C'};
  int steam_temperature_{0};
  int target_steam_temperature_{0};
  int hx_temperature_{0};
  int boost_countdown_{0};
  int shot_seconds_{0};
  uint32_t shot_count_{0};
  uint32_t last_rx_ms_{0};
  uint32_t last_valid_frame_ms_{0};
  uint32_t last_data_publish_ms_{0};
  uint32_t last_uptime_ms_{0};
  uint32_t uptime_wraps_{0};
  uint32_t pump_off_since_ms_{0};
  uint32_t shot_started_ms_{0};
  uint32_t shot_stopped_ms_{0};
};

}  // namespace marax
}  // namespace esphome
