#pragma once

#include <array>
#include <cstdint>

#include "esphome/components/binary_sensor/binary_sensor.h"
#include "esphome/components/number/number.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/components/text_sensor/text_sensor.h"
#include "esphome/components/uart/uart.h"
#include "esphome/core/component.h"
#include "command_arbiter.h"
#include "fumis_frame.h"

namespace esphome::time {
class RealTimeClock;
}

namespace esphome::palazzetti {

#ifdef USE_PALAZZETTI_CLIMATE
class PalazzettiClimate;
#endif

enum class TransactionKind : uint8_t {
  TRANSACTION_NONE,
  TRANSACTION_READ_STATUS,
  TRANSACTION_READ_IDENTITY_PRIMARY,
  TRANSACTION_READ_IDENTITY_SECONDARY,
  TRANSACTION_READ_DATE_TIME,
  TRANSACTION_READ_TEMPERATURES_PRIMARY,
  TRANSACTION_READ_TEMPERATURES_SECONDARY,
  TRANSACTION_READ_POWER,
  TRANSACTION_READ_FANS,
  TRANSACTION_READ_DPRESS_TARGET,
  TRANSACTION_READ_DPRESS_ACTUAL,
  TRANSACTION_READ_PELLET_QUANTITY_USED,
  TRANSACTION_READ_SETPOINT_CANDIDATE_1C33,
  TRANSACTION_READ_SETPOINT_CANDIDATE_1C54,
  TRANSACTION_READ_UI_CONFIG,
  TRANSACTION_READ_ROOM_FAN_CANDIDATE,
  TRANSACTION_READ_CHRONO_STATUS,
  TRANSACTION_READ_AUX_2066,
  TRANSACTION_READ_AUX_206E,
  TRANSACTION_READ_AUX_2076,
  TRANSACTION_READ_AUX_2082,
  TRANSACTION_READ_AUX_203C,
  TRANSACTION_WRITE_START,
  TRANSACTION_WRITE_STOP,
  TRANSACTION_READ_STATUS_CONFIRM,
  TRANSACTION_WRITE_ROOM_FAN,
  TRANSACTION_READ_ROOM_FAN_CONFIRM,
  TRANSACTION_WRITE_DATE_TIME,
  TRANSACTION_READ_DATE_TIME_CONFIRM,
  TRANSACTION_WRITE_SETPOINT,
  TRANSACTION_READ_SETPOINT_CONFIRM,
  TRANSACTION_WRITE_POWER,
  TRANSACTION_READ_POWER_CONFIRM,
};

enum class LinkState : uint8_t {
  LINK_IDLE,
  LINK_WAITING_RESPONSE,
  LINK_BACKOFF,
};

enum class LoopbackMode : uint8_t {
  LOOPBACK_UNKNOWN,
  LOOPBACK_PRESENT,
  LOOPBACK_ABSENT,
};

/**
 * Non-blocking Fumis transport and minimal telemetry hub.
 *
 * A transaction is sent only after a checksum-valid stove poll. Each state
 * transition is driven from loop(); no UART wait or retry blocks ESPHome's loop.
 */
class PalazzettiComponent final : public PollingComponent, public uart::UARTDevice {
 public:
  void setup() override;
  void loop() override;
  void update() override;
  void dump_config() override;

  void set_control_enabled(bool control_enabled) { this->control_enabled_ = control_enabled; }
  void set_time(time::RealTimeClock *time) { this->time_ = time; }
  void request_identity_refresh();
  command::Rejection request_power(uint8_t value, uint32_t expires_at);
  command::Rejection request_setpoint(uint8_t value, uint32_t expires_at);
  command::Rejection request_room_fan(uint8_t value, uint32_t expires_at);
  command::Rejection request_clock_sync(uint32_t expires_at);
  command::Rejection request_start(uint32_t expires_at);
  command::Rejection request_stop(uint32_t expires_at);
  bool is_control_enabled() const { return this->control_enabled_; }
  bool is_connected() const { return this->connected_; }
  bool has_status() const { return this->has_status_; }
  uint16_t get_status() const { return this->last_status_; }
  bool has_temperatures() const { return this->has_temperatures_; }
  const std::array<float, 5> &get_temperatures() const { return this->temperatures_; }
  bool has_power() const { return this->has_power_; }
  uint8_t get_power() const { return this->power_; }
  bool has_fans() const { return this->has_fans_; }
  uint16_t get_fan_1_value() const { return this->fan_1_value_; }
  uint16_t get_fan_2_value() const { return this->fan_2_value_; }
  uint16_t get_fan_1_rpm() const { return this->fan_1_rpm_; }
  uint8_t get_setpoint() const { return this->setpoint_; }
  uint8_t get_room_fan() const { return this->room_fan_; }
  bool has_pellet_quantity_used() const { return this->has_pellet_quantity_used_; }
  uint16_t get_pellet_quantity_used() const { return this->pellet_quantity_used_; }
  const char *get_last_command_result() const { return this->last_command_result_; }
  uint32_t get_last_communication_ms() const { return this->last_communication_ms_; }
  bool has_identity() const { return this->has_identity_; }
  uint16_t get_model() const { return this->model_; }
  uint16_t get_version() const { return this->version_; }
  uint16_t get_core() const { return this->core_; }
  bool has_ui_config() const { return this->has_ui_config_; }
  uint8_t get_ui_config() const { return this->ui_config_; }
  bool is_data_fresh(uint32_t now) const {
    return this->connected_ && this->has_status_ && now - this->last_communication_ms_ <= CACHE_MAX_AGE_MS;
  }
  void set_connected_binary_sensor(binary_sensor::BinarySensor *sensor) { this->connected_binary_sensor_ = sensor; }
  void set_data_fresh_binary_sensor(binary_sensor::BinarySensor *sensor) { this->data_fresh_binary_sensor_ = sensor; }
  void set_status_text_sensor(text_sensor::TextSensor *sensor) { this->status_text_sensor_ = sensor; }
  void set_status_detail_text_sensor(text_sensor::TextSensor *sensor) { this->status_detail_text_sensor_ = sensor; }
  void set_identity_text_sensor(text_sensor::TextSensor *sensor) { this->identity_text_sensor_ = sensor; }
  void set_date_time_text_sensor(text_sensor::TextSensor *sensor) { this->date_time_text_sensor_ = sensor; }
  void set_command_result_text_sensor(text_sensor::TextSensor *sensor) { this->command_result_text_sensor_ = sensor; }
  void set_communication_error_sensor(sensor::Sensor *sensor) { this->communication_error_sensor_ = sensor; }
  void set_power_control_number(number::Number *number) { this->power_control_number_ = number; }
  void set_setpoint_control_number(number::Number *number) { this->setpoint_control_number_ = number; }
  void set_room_fan_control_number(number::Number *number) { this->room_fan_control_number_ = number; }
#ifdef USE_PALAZZETTI_CLIMATE
  void set_climate(PalazzettiClimate *climate) { this->climate_ = climate; }
#endif
  void set_temperature_sensor(uint8_t index, sensor::Sensor *sensor) {
    if (index < this->temperature_sensors_.size())
      this->temperature_sensors_[index] = sensor;
  }
  void set_power_sensor(sensor::Sensor *sensor) { this->power_sensor_ = sensor; }
  void set_setpoint_candidate_1c33_raw_sensor(sensor::Sensor *sensor) { this->setpoint_candidate_1c33_raw_sensor_ = sensor; }
  void set_setpoint_candidate_1c54_raw_sensor(sensor::Sensor *sensor) { this->setpoint_candidate_1c54_raw_sensor_ = sensor; }
  void set_ui_config_raw_sensor(sensor::Sensor *sensor) { this->ui_config_raw_sensor_ = sensor; }
  void set_room_fan_candidate_raw_sensor(sensor::Sensor *sensor) { this->room_fan_candidate_raw_sensor_ = sensor; }
  void set_chrono_status_raw_sensor(sensor::Sensor *sensor) { this->chrono_status_raw_sensor_ = sensor; }
  void set_aux_raw_sensor(uint8_t index, sensor::Sensor *sensor) { if (index < this->aux_raw_sensors_.size()) this->aux_raw_sensors_[index] = sensor; }
  void set_fan_1_value_sensor(sensor::Sensor *sensor) { this->fan_1_value_sensor_ = sensor; }
  void set_fan_2_value_sensor(sensor::Sensor *sensor) { this->fan_2_value_sensor_ = sensor; }
  void set_fan_1_rpm_sensor(sensor::Sensor *sensor) { this->fan_1_rpm_sensor_ = sensor; }
  void set_dpress_target_sensor(sensor::Sensor *sensor) { this->dpress_target_sensor_ = sensor; }
  void set_dpress_actual_sensor(sensor::Sensor *sensor) { this->dpress_actual_sensor_ = sensor; }
  void set_pellet_quantity_used_raw_sensor(sensor::Sensor *sensor) { this->pellet_quantity_used_raw_sensor_ = sensor; }

 protected:
  static constexpr uint16_t STATUS_ADDRESS = 0x201C;
  static constexpr uint16_t IDENTITY_PRIMARY_ADDRESS = 0x1E00;
  static constexpr uint16_t IDENTITY_SECONDARY_ADDRESS = 0x1E08;
  static constexpr uint16_t DATE_TIME_ADDRESS = 0x204E;
  static constexpr uint16_t TEMPERATURES_ADDRESS = 0x200A;
  static constexpr uint16_t TEMPERATURE_5_ADDRESS = 0x2012;
  static constexpr uint16_t POWER_ADDRESS = 0x202A;
  static constexpr uint16_t FANS_ADDRESS = 0x2024;
  static constexpr uint16_t DPRESS_TARGET_ADDRESS = 0x2000;
  static constexpr uint16_t DPRESS_ACTUAL_ADDRESS = 0x2020;
  static constexpr uint16_t PELLET_QUANTITY_USED_ADDRESS = 0x2002;
  static constexpr uint16_t SETPOINT_CANDIDATE_1C33_ADDRESS = 0x1C33;
  static constexpr uint16_t SETPOINT_CANDIDATE_1C54_ADDRESS = 0x1C54;
  static constexpr uint16_t UI_CONFIG_ADDRESS = 0x1C4C;
  static constexpr uint16_t ROOM_FAN_CANDIDATE_ADDRESS = 0x2036;
  static constexpr uint16_t CHRONO_STATUS_ADDRESS = 0x207E;
  static constexpr std::array<uint16_t, 5> AUX_READ_ADDRESSES{{0x2066, 0x206E, 0x2076, 0x2082, 0x203C}};
  static constexpr uint16_t START_STOP_ADDRESS = 0x2044;
  // Exact identity observed on the only reviewed Hydro 16 target. New models
  // remain control-disabled until their command semantics are independently proven.
  static constexpr uint16_t POWER_CAPABLE_MODEL = 18;
  static constexpr uint16_t POWER_CAPABLE_VERSION = 46;
  static constexpr uint16_t POWER_CAPABLE_CORE = 132;
  static constexpr uint32_t RESPONSE_TIMEOUT_MS = 80;
  static constexpr uint32_t CLOCK_CONFIRM_SETTLE_MS = 500;
  // Two default 15-second polling intervals; cache values remain observable but
  // must not be used as fresh state after this conservative bound.
  static constexpr uint32_t CACHE_MAX_AGE_MS = 30000;
  static constexpr uint32_t RETRY_BACKOFF_MS = 500;
  static constexpr uint32_t POLL_GUARD_MS = 2;
  static constexpr uint32_t POLL_GUARD_TIMEOUT_ID = 0;

  void handle_frame_(const protocol::FumisFrame &frame, uint32_t now);
  void start_read_(uint32_t now);
  void schedule_pending_command_(uint32_t now);
  command::Context command_context_(uint32_t now) const;
  bool has_power_control_capability_() const;
  void fail_transaction_(const char *reason, uint32_t now);
  void publish_connection_(bool connected);
  void publish_cache_freshness_(uint32_t now);
  void publish_status_(uint16_t status);
  void publish_command_result_(const char *result);
  void publish_identity_(const protocol::FumisFrame &frame);
  void publish_date_time_(const protocol::FumisFrame &frame);
  void publish_temperatures_(uint16_t temperature_5_raw);
  void publish_power_(const protocol::FumisFrame &frame);
  void publish_fans_(const protocol::FumisFrame &frame);
  void publish_dpress_target_(const protocol::FumisFrame &frame);
  void publish_dpress_actual_(const protocol::FumisFrame &frame);
  void publish_pellet_quantity_used_raw_(const protocol::FumisFrame &frame);
  void commit_success_();
  TransactionKind next_after_status_() const;
  TransactionKind next_after_identity_() const;
  TransactionKind next_after_date_time_() const;
  TransactionKind next_after_temperatures_() const;
  TransactionKind next_after_power_() const;
  TransactionKind next_after_fans_() const;
  TransactionKind next_auxiliary_read_(uint8_t after) const;
  bool has_identity_subscribers_() const;
  bool has_date_time_subscribers_() const;
  bool has_temperature_subscribers_() const;
  bool has_fan_subscribers_() const;
  bool has_dpress_subscribers_() const;
  bool has_pellet_quantity_used_raw_subscribers_() const;

  protocol::FumisFrameParser frame_parser_;
  protocol::FumisFrame request_frame_{};
  std::array<uint8_t, 8> pending_identity_{};
  std::array<uint8_t, 8> pending_temperatures_{};
  std::array<float, 5> temperatures_{};
  uint32_t response_deadline_{0};
  uint32_t next_request_at_{0};
  uint32_t last_communication_ms_{0};
  uint16_t last_status_{0};
  const char *last_command_result_{"not requested"};
  uint16_t model_{0};
  uint16_t version_{0};
  uint16_t core_{0};
  uint16_t fan_1_value_{0};
  uint16_t fan_2_value_{0};
  uint16_t fan_1_rpm_{0};
  uint16_t pellet_quantity_used_{0};
  uint8_t setpoint_{0};
  uint8_t room_fan_{0xFF};
  uint8_t power_{0};
  uint8_t consecutive_failures_{0};
  uint8_t pending_power_{0};
  uint8_t pending_setpoint_{0};
  uint8_t pending_room_fan_{0};
  uint8_t pending_clock_second_{0}, pending_clock_minute_{0}, pending_clock_hour_{0};
  uint8_t pending_clock_day_{0}, pending_clock_month_{0}, pending_clock_year_{0}, pending_clock_weekday_{0};
  bool pending_power_confirmation_{false};
  bool pending_setpoint_confirmation_{false};
  bool pending_room_fan_confirmation_{false};
  bool pending_clock_confirmation_{false};
  bool pending_start_stop_confirmation_{false};
  bool pending_start_command_{false};
  uint16_t pending_status_before_{0};
  uint8_t ui_config_{0};
  bool has_ui_config_{false};
  command::Arbiter command_arbiter_{};
  TransactionKind active_transaction_{TransactionKind::TRANSACTION_NONE};
  LinkState link_state_{LinkState::LINK_IDLE};
  LoopbackMode loopback_mode_{LoopbackMode::LOOPBACK_UNKNOWN};
  bool control_enabled_{false};
  time::RealTimeClock *time_{nullptr};
  bool connected_{false};
  bool has_status_{false};
  bool has_temperatures_{false};
  bool has_power_{false};
  bool has_fans_{false};
  bool has_identity_{false};
  bool has_pellet_quantity_used_{false};
  bool last_published_data_fresh_{false};

  binary_sensor::BinarySensor *connected_binary_sensor_{nullptr};
  binary_sensor::BinarySensor *data_fresh_binary_sensor_{nullptr};
  text_sensor::TextSensor *status_text_sensor_{nullptr};
  text_sensor::TextSensor *status_detail_text_sensor_{nullptr};
  text_sensor::TextSensor *identity_text_sensor_{nullptr};
  text_sensor::TextSensor *date_time_text_sensor_{nullptr};
  text_sensor::TextSensor *command_result_text_sensor_{nullptr};
  sensor::Sensor *communication_error_sensor_{nullptr};
  number::Number *power_control_number_{nullptr};
  number::Number *setpoint_control_number_{nullptr};
  number::Number *room_fan_control_number_{nullptr};
#ifdef USE_PALAZZETTI_CLIMATE
  PalazzettiClimate *climate_{nullptr};
#endif
  std::array<sensor::Sensor *, 5> temperature_sensors_{};
  sensor::Sensor *power_sensor_{nullptr};
  sensor::Sensor *setpoint_candidate_1c33_raw_sensor_{nullptr};
  sensor::Sensor *setpoint_candidate_1c54_raw_sensor_{nullptr};
  sensor::Sensor *ui_config_raw_sensor_{nullptr};
  sensor::Sensor *room_fan_candidate_raw_sensor_{nullptr};
  sensor::Sensor *chrono_status_raw_sensor_{nullptr};
  std::array<sensor::Sensor *, 5> aux_raw_sensors_{};
  sensor::Sensor *fan_1_value_sensor_{nullptr};
  sensor::Sensor *fan_2_value_sensor_{nullptr};
  sensor::Sensor *fan_1_rpm_sensor_{nullptr};
  sensor::Sensor *dpress_target_sensor_{nullptr};
  sensor::Sensor *dpress_actual_sensor_{nullptr};
  sensor::Sensor *pellet_quantity_used_raw_sensor_{nullptr};
};

}  // namespace esphome::palazzetti
