#include "palazzetti.h"
#ifdef USE_PALAZZETTI_CLIMATE
#include "climate/climate.h"
#endif
#include "esphome/components/time/real_time_clock.h"

#include <cstring>

#include "esphome/core/application.h"
#include "esphome/core/log.h"

namespace esphome::palazzetti {

ESPHOME_LOG_TAG(TAG, "palazzetti");

void PalazzettiComponent::request_identity_refresh() {
  // Read-only operation. It never emits a write and simply allows the next
  // poll cycle to repeat the two-frame identity discovery.
  this->has_identity_ = false;
  if (this->link_state_ == LinkState::LINK_IDLE && this->active_transaction_ == TransactionKind::TRANSACTION_NONE)
    this->active_transaction_ = TransactionKind::TRANSACTION_READ_STATUS;
}

command::Rejection PalazzettiComponent::request_start(uint32_t expires_at) {
  // WPalaControl issues ON blindly, but expose it only from a confirmed off state.
  if (this->last_status_ != 0 && this->last_status_ != 1) {
    this->publish_command_result_("rejected");
    return command::Rejection::STALE_STATE;
  }
  const auto rejection = this->command_arbiter_.enqueue(command::Kind::START, 0, expires_at,
                                                          this->command_context_(App.get_loop_component_start_time()));
  this->publish_command_result_(rejection == command::Rejection::ACCEPTED ? "queued" : "rejected");
  return rejection;
}

command::Rejection PalazzettiComponent::request_stop(uint32_t expires_at) {
  const auto rejection = this->command_arbiter_.enqueue(command::Kind::STOP, 0, expires_at,
                                                          this->command_context_(App.get_loop_component_start_time()));
  this->publish_command_result_(rejection == command::Rejection::ACCEPTED ? "queued" : "rejected");
  return rejection;
}

command::Rejection PalazzettiComponent::request_clock_sync(uint32_t expires_at) {
  if (this->time_ == nullptr) {
    this->publish_command_result_("rejected");
    return command::Rejection::CAPABILITY_UNKNOWN;
  }
  const auto time = this->time_->now();
  if (!time.is_valid() || time.year < 2000 || time.year > 2099) {
    this->publish_command_result_("rejected");
    return command::Rejection::CAPABILITY_UNKNOWN;
  }
  const auto rejection = this->command_arbiter_.enqueue(command::Kind::SYNC_CLOCK, 0, expires_at,
                                                          this->command_context_(App.get_loop_component_start_time()));
  if (rejection != command::Rejection::ACCEPTED) {
    this->publish_command_result_("rejected");
    return rejection;
  }
  this->pending_clock_second_ = time.second;
  this->pending_clock_minute_ = time.minute;
  this->pending_clock_hour_ = time.hour;
  this->pending_clock_weekday_ = time.day_of_week;
  this->pending_clock_day_ = time.day_of_month;
  this->pending_clock_month_ = time.month;
  this->pending_clock_year_ = time.year - 2000;
  this->publish_command_result_("queued");
  return rejection;
}

command::Rejection PalazzettiComponent::request_room_fan(uint8_t value, uint32_t expires_at) {
  if (value > 7) {
    this->publish_command_result_("rejected");
    return command::Rejection::INVALID_EXPIRY;
  }
  const auto rejection = this->command_arbiter_.enqueue(command::Kind::SET_ROOM_FAN, value, expires_at,
                                                          this->command_context_(App.get_loop_component_start_time()));
  this->publish_command_result_(rejection == command::Rejection::ACCEPTED ? "queued" : "rejected");
  return rejection;
}

command::Rejection PalazzettiComponent::request_setpoint(uint8_t value, uint32_t expires_at) {
  if (value < 30 || value > 80) {
    this->publish_command_result_("rejected");
    return command::Rejection::INVALID_EXPIRY;
  }
  const auto rejection = this->command_arbiter_.enqueue(command::Kind::SET_SETPOINT, value, expires_at,
                                                          this->command_context_(App.get_loop_component_start_time()));
  this->publish_command_result_(rejection == command::Rejection::ACCEPTED ? "queued" : "rejected");
  return rejection;
}

command::Rejection PalazzettiComponent::request_power(uint8_t value, uint32_t expires_at) {
  if (value < 1 || value > 5) {
    this->publish_command_result_("rejected");
    return command::Rejection::INVALID_EXPIRY;
  }
  const auto rejection = this->command_arbiter_.enqueue(command::Kind::SET_POWER, value, expires_at,
                                                          this->command_context_(App.get_loop_component_start_time()));
  this->publish_command_result_(rejection == command::Rejection::ACCEPTED ? "queued" : "rejected");
  return rejection;
}

void PalazzettiComponent::setup() {
  this->publish_connection_(false);
  ESP_LOGCONFIG(TAG, "Palazzetti:");
  ESP_LOGCONFIG(TAG, "  Controls enabled: %s", this->control_enabled_ ? "YES" : "NO");
}

void PalazzettiComponent::dump_config() {
  ESP_LOGCONFIG(TAG, "Palazzetti:");
  LOG_UPDATE_INTERVAL(this);
  ESP_LOGCONFIG(TAG, "  Controls enabled: %s", this->control_enabled_ ? "YES" : "NO");
}

void PalazzettiComponent::update() {
  // Reading is deliberately bounded to one transaction per update. A failed
  // poll does not replay a command, and there are no automatic control writes.
  if (this->link_state_ == LinkState::LINK_IDLE && this->active_transaction_ == TransactionKind::TRANSACTION_NONE)
    this->active_transaction_ = TransactionKind::TRANSACTION_READ_STATUS;
}

void PalazzettiComponent::loop() {
  const uint32_t now = App.get_loop_component_start_time();
  this->read_available([this, now](uint8_t byte) { this->frame_parser_.feed(byte, [this, now](const auto &frame) {
    this->handle_frame_(frame, now);
  }); });

  if (this->link_state_ == LinkState::LINK_WAITING_RESPONSE && now >= this->response_deadline_)
    this->fail_transaction_("response timeout", now);

  if (this->link_state_ == LinkState::LINK_BACKOFF && now >= this->next_request_at_)
    this->link_state_ = LinkState::LINK_IDLE;

  this->publish_cache_freshness_(now);
  this->schedule_pending_command_(now);
}

void PalazzettiComponent::handle_frame_(const protocol::FumisFrame &frame, uint32_t now) {
  if (frame.bytes[0] == protocol::FumisFrame::POLL && this->link_state_ == LinkState::LINK_IDLE &&
      this->active_transaction_ != TransactionKind::TRANSACTION_NONE && now >= this->next_request_at_) {
    this->set_timeout(POLL_GUARD_TIMEOUT_ID, POLL_GUARD_MS,
                      [this]() { this->start_read_(App.get_loop_component_start_time()); });
    return;
  }

  if (frame.bytes[0] != protocol::FumisFrame::RESPONSE || this->link_state_ != LinkState::LINK_WAITING_RESPONSE)
    return;

  // V1 adapters return an echo of the request. It is structurally identical
  // to a read response, so it must be consumed before decoding telemetry.
  if (frame == this->request_frame_) {
    this->loopback_mode_ = LoopbackMode::LOOPBACK_PRESENT;
    return;
  }
  if (this->loopback_mode_ == LoopbackMode::LOOPBACK_UNKNOWN)
    this->loopback_mode_ = LoopbackMode::LOOPBACK_ABSENT;

  switch (this->active_transaction_) {
    case TransactionKind::TRANSACTION_WRITE_POWER:
    case TransactionKind::TRANSACTION_WRITE_SETPOINT:
    case TransactionKind::TRANSACTION_WRITE_ROOM_FAN:
    case TransactionKind::TRANSACTION_WRITE_DATE_TIME:
    case TransactionKind::TRANSACTION_WRITE_START:
    case TransactionKind::TRANSACTION_WRITE_STOP:
      // A write has no reliable Fumis response; confirmation uses the next read.
      return;
    case TransactionKind::TRANSACTION_READ_STATUS_CONFIRM: {
      const uint16_t status = frame.word_at(1);
      this->last_status_ = status;
      this->publish_status_(status);
      // A changed STATUS alone is not confirmation: e.g. 0xF1 is the
      // WPalaControl Chimney Alarm status, not a successful Stop state.
      const bool confirmed = this->pending_start_command_ ? (status >= 2 && status <= 9)
                                                           : (status == 0 || status == 1 || (status >= 10 && status <= 12));
      this->publish_command_result_(confirmed ? "confirmed" : "uncertain");
      ESP_LOGI(TAG, "Fumis start/stop command %s: status 0x%04X", confirmed ? "confirmed" : "delivery uncertain", status);
      this->pending_start_stop_confirmation_ = false;
      this->pending_start_command_ = false;
      this->active_transaction_ = TransactionKind::TRANSACTION_NONE;
      this->link_state_ = LinkState::LINK_IDLE;
      this->commit_success_();
      return;
    }
    case TransactionKind::TRANSACTION_READ_STATUS:
      this->last_status_ = frame.word_at(1);
      this->publish_status_(this->last_status_);
#ifdef USE_PALAZZETTI_CLIMATE
      if (this->climate_ != nullptr) {
        this->climate_->update_status(this->last_status_);
        if (this->has_temperatures_)
          this->climate_->update_temperature(this->temperatures_[0]);
      }
#endif
      this->active_transaction_ = this->next_after_status_();
      this->link_state_ = LinkState::LINK_IDLE;
      this->commit_success_();
      return;
    case TransactionKind::TRANSACTION_READ_IDENTITY_PRIMARY:
      std::memcpy(this->pending_identity_.data(), frame.bytes.data() + 1, this->pending_identity_.size());
      this->active_transaction_ = TransactionKind::TRANSACTION_READ_IDENTITY_SECONDARY;
      this->link_state_ = LinkState::LINK_IDLE;
      return;
    case TransactionKind::TRANSACTION_READ_IDENTITY_SECONDARY:
      this->publish_identity_(frame);
      this->active_transaction_ = this->next_after_identity_();
      this->link_state_ = LinkState::LINK_IDLE;
      this->commit_success_();
      return;
    case TransactionKind::TRANSACTION_READ_DATE_TIME:
      this->publish_date_time_(frame);
      this->active_transaction_ = this->next_after_date_time_();
      this->link_state_ = LinkState::LINK_IDLE;
      this->commit_success_();
      return;
    case TransactionKind::TRANSACTION_READ_DATE_TIME_CONFIRM: {
      this->publish_date_time_(frame);
      const bool confirmed = frame.bytes[3] == this->pending_clock_hour_ && frame.bytes[5] == this->pending_clock_day_ &&
                             frame.bytes[6] == this->pending_clock_month_ && frame.bytes[7] == this->pending_clock_year_;
      this->publish_command_result_(confirmed ? "confirmed" : "uncertain");
      ESP_LOGI(TAG, "Fumis clock command %s", confirmed ? "confirmed" : "delivery uncertain");
      this->pending_clock_confirmation_ = false;
      this->active_transaction_ = TransactionKind::TRANSACTION_NONE;
      this->link_state_ = LinkState::LINK_IDLE;
      this->commit_success_();
      return;
    }
    case TransactionKind::TRANSACTION_READ_TEMPERATURES_PRIMARY:
      std::memcpy(this->pending_temperatures_.data(), frame.bytes.data() + 1, this->pending_temperatures_.size());
      this->active_transaction_ = TransactionKind::TRANSACTION_READ_TEMPERATURES_SECONDARY;
      this->link_state_ = LinkState::LINK_IDLE;
      return;
    case TransactionKind::TRANSACTION_READ_TEMPERATURES_SECONDARY:
      this->publish_temperatures_(frame.word_at(1));
      this->active_transaction_ = this->next_after_temperatures_();
      this->link_state_ = LinkState::LINK_IDLE;
      this->commit_success_();
      return;
    case TransactionKind::TRANSACTION_READ_POWER:
      this->publish_power_(frame);
      this->active_transaction_ = this->next_after_power_();
      this->link_state_ = LinkState::LINK_IDLE;
      this->commit_success_();
      return;
    case TransactionKind::TRANSACTION_READ_POWER_CONFIRM:
      this->publish_power_(frame);
      if (frame.bytes[1] != this->pending_power_) {
        ESP_LOGW(TAG, "Fumis power command delivery uncertain: read-back %u, expected %u", frame.bytes[1], this->pending_power_);
        this->publish_command_result_("uncertain");
      } else {
        ESP_LOGI(TAG, "Fumis power command confirmed: read-back %u", frame.bytes[1]);
        this->publish_command_result_("confirmed");
      }
      this->pending_power_confirmation_ = false;
      this->active_transaction_ = TransactionKind::TRANSACTION_NONE;
      this->link_state_ = LinkState::LINK_IDLE;
      this->commit_success_();
      return;
    case TransactionKind::TRANSACTION_READ_SETPOINT_CONFIRM:
      if (frame.bytes[1] == this->pending_setpoint_) {
        ESP_LOGI(TAG, "Fumis setpoint command confirmed: read-back %u", frame.bytes[1]);
        this->publish_command_result_("confirmed");
      } else {
        ESP_LOGW(TAG, "Fumis setpoint delivery uncertain: read-back %u, expected %u", frame.bytes[1], this->pending_setpoint_);
        this->publish_command_result_("uncertain");
      }
      this->pending_setpoint_confirmation_ = false;
      this->active_transaction_ = TransactionKind::TRANSACTION_NONE;
      this->link_state_ = LinkState::LINK_IDLE;
      this->commit_success_();
      return;
    case TransactionKind::TRANSACTION_READ_ROOM_FAN_CONFIRM:
      if (frame.bytes[1] == this->pending_room_fan_) {
        ESP_LOGI(TAG, "Fumis room fan command confirmed: read-back %u", frame.bytes[1]);
        this->publish_command_result_("confirmed");
      } else {
        ESP_LOGW(TAG, "Fumis room fan delivery uncertain: read-back %u, expected %u", frame.bytes[1], this->pending_room_fan_);
        this->publish_command_result_("uncertain");
      }
      this->pending_room_fan_confirmation_ = false;
      this->active_transaction_ = TransactionKind::TRANSACTION_NONE;
      this->link_state_ = LinkState::LINK_IDLE;
      this->commit_success_();
      return;
    case TransactionKind::TRANSACTION_READ_FANS:
      this->publish_fans_(frame);
      this->active_transaction_ = this->next_after_fans_();
      this->link_state_ = LinkState::LINK_IDLE;
      this->commit_success_();
      return;
    case TransactionKind::TRANSACTION_READ_DPRESS_TARGET:
      this->publish_dpress_target_(frame);
      this->active_transaction_ = TransactionKind::TRANSACTION_READ_DPRESS_ACTUAL;
      this->link_state_ = LinkState::LINK_IDLE;
      return;
    case TransactionKind::TRANSACTION_READ_DPRESS_ACTUAL:
      this->publish_dpress_actual_(frame);
      this->active_transaction_ = this->has_pellet_quantity_used_raw_subscribers_()
                                      ? TransactionKind::TRANSACTION_READ_PELLET_QUANTITY_USED
                                      : this->next_auxiliary_read_(0);
      this->link_state_ = LinkState::LINK_IDLE;
      return;
    case TransactionKind::TRANSACTION_READ_PELLET_QUANTITY_USED:
      this->publish_pellet_quantity_used_raw_(frame);
      this->active_transaction_ = this->setpoint_candidate_1c33_raw_sensor_ != nullptr
                                      ? TransactionKind::TRANSACTION_READ_SETPOINT_CANDIDATE_1C33
                                      : (this->setpoint_candidate_1c54_raw_sensor_ != nullptr
                                             ? TransactionKind::TRANSACTION_READ_SETPOINT_CANDIDATE_1C54
                                             : TransactionKind::TRANSACTION_NONE);
      this->link_state_ = LinkState::LINK_IDLE;
      this->commit_success_();
      return;
    case TransactionKind::TRANSACTION_READ_SETPOINT_CANDIDATE_1C33:
      if (this->setpoint_candidate_1c33_raw_sensor_ != nullptr)
        this->setpoint_candidate_1c33_raw_sensor_->publish_state(frame.bytes[1]);
      this->active_transaction_ = this->setpoint_candidate_1c54_raw_sensor_ != nullptr
                                      ? TransactionKind::TRANSACTION_READ_SETPOINT_CANDIDATE_1C54
                                      : TransactionKind::TRANSACTION_NONE;
      this->link_state_ = LinkState::LINK_IDLE;
      return;
    case TransactionKind::TRANSACTION_READ_SETPOINT_CANDIDATE_1C54:
      this->setpoint_ = frame.bytes[1];
      if (this->setpoint_candidate_1c54_raw_sensor_ != nullptr)
        this->setpoint_candidate_1c54_raw_sensor_->publish_state(frame.bytes[1]);
      if (this->setpoint_control_number_ != nullptr)
        this->setpoint_control_number_->publish_state(frame.bytes[1]);
#ifdef USE_PALAZZETTI_CLIMATE
      if (this->climate_ != nullptr)
        this->climate_->update_target(frame.bytes[1]);
#endif
      this->active_transaction_ = this->ui_config_raw_sensor_ != nullptr ? TransactionKind::TRANSACTION_READ_UI_CONFIG
                                                                           : TransactionKind::TRANSACTION_NONE;
      this->link_state_ = LinkState::LINK_IDLE;
      return;
    case TransactionKind::TRANSACTION_READ_UI_CONFIG:
      this->ui_config_ = frame.bytes[1];
      this->has_ui_config_ = true;
      if (this->ui_config_raw_sensor_ != nullptr)
        this->ui_config_raw_sensor_->publish_state(frame.bytes[1]);
      this->active_transaction_ = this->room_fan_candidate_raw_sensor_ != nullptr
                                      ? TransactionKind::TRANSACTION_READ_ROOM_FAN_CANDIDATE
                                      : TransactionKind::TRANSACTION_NONE;
      this->link_state_ = LinkState::LINK_IDLE;
      this->commit_success_();
      return;
    case TransactionKind::TRANSACTION_READ_ROOM_FAN_CANDIDATE:
      this->room_fan_ = frame.bytes[1];
      if (this->room_fan_candidate_raw_sensor_ != nullptr)
        this->room_fan_candidate_raw_sensor_->publish_state(frame.bytes[1]);
      if (this->room_fan_control_number_ != nullptr)
        this->room_fan_control_number_->publish_state(frame.bytes[1]);
      this->active_transaction_ = this->chrono_status_raw_sensor_ != nullptr
                                      ? TransactionKind::TRANSACTION_READ_CHRONO_STATUS
                                      : this->next_auxiliary_read_(0);
      this->link_state_ = LinkState::LINK_IDLE;
      this->commit_success_();
      return;
    case TransactionKind::TRANSACTION_READ_CHRONO_STATUS:
      if (this->chrono_status_raw_sensor_ != nullptr)
        this->chrono_status_raw_sensor_->publish_state(frame.bytes[1]);
      this->active_transaction_ = this->next_auxiliary_read_(0);
      this->link_state_ = LinkState::LINK_IDLE;
      this->commit_success_();
      return;
    case TransactionKind::TRANSACTION_READ_AUX_2066:
    case TransactionKind::TRANSACTION_READ_AUX_206E:
    case TransactionKind::TRANSACTION_READ_AUX_2076:
    case TransactionKind::TRANSACTION_READ_AUX_2082:
    case TransactionKind::TRANSACTION_READ_AUX_203C: {
      const uint8_t index = static_cast<uint8_t>(this->active_transaction_) -
                            static_cast<uint8_t>(TransactionKind::TRANSACTION_READ_AUX_2066);
      if (this->aux_raw_sensors_[index] != nullptr)
        this->aux_raw_sensors_[index]->publish_state(frame.word_at(1));
      this->active_transaction_ = this->next_auxiliary_read_(index + 1);
      this->link_state_ = LinkState::LINK_IDLE;
      this->commit_success_();
      return;
    }
    case TransactionKind::TRANSACTION_NONE:
      return;
  }
}

void PalazzettiComponent::start_read_(uint32_t now) {
  if (this->link_state_ != LinkState::LINK_IDLE)
    return;

  uint16_t address{};
  switch (this->active_transaction_) {
    case TransactionKind::TRANSACTION_READ_STATUS:
      address = STATUS_ADDRESS;
      break;
    case TransactionKind::TRANSACTION_READ_IDENTITY_PRIMARY:
      address = IDENTITY_PRIMARY_ADDRESS;
      break;
    case TransactionKind::TRANSACTION_READ_IDENTITY_SECONDARY:
      address = IDENTITY_SECONDARY_ADDRESS;
      break;
    case TransactionKind::TRANSACTION_READ_DATE_TIME:
      address = DATE_TIME_ADDRESS;
      break;
    case TransactionKind::TRANSACTION_READ_TEMPERATURES_PRIMARY:
      address = TEMPERATURES_ADDRESS;
      break;
    case TransactionKind::TRANSACTION_READ_TEMPERATURES_SECONDARY:
      address = TEMPERATURE_5_ADDRESS;
      break;
    case TransactionKind::TRANSACTION_READ_POWER:
    case TransactionKind::TRANSACTION_READ_POWER_CONFIRM:
      address = POWER_ADDRESS;
      break;
    case TransactionKind::TRANSACTION_WRITE_POWER: {
      this->request_frame_ = protocol::FumisFrame::write(POWER_ADDRESS, this->pending_power_);
      this->write_array(this->request_frame_.bytes.data(), this->request_frame_.bytes.size());
      const auto flush_result = this->flush();
      if (flush_result != uart::UARTFlushResult::UART_FLUSH_RESULT_SUCCESS &&
          flush_result != uart::UARTFlushResult::UART_FLUSH_RESULT_ASSUMED_SUCCESS) {
        this->fail_transaction_("power write flush failure", now);
        return;
      }
      // Fumis writes have no reliable response. The request was removed from the
      // arbiter before transmission, so an uncertain write is never replayed.
      ESP_LOGI(TAG, "Fumis power write dispatched: requested %u; awaiting read-back", this->pending_power_);
      this->active_transaction_ = TransactionKind::TRANSACTION_READ_POWER_CONFIRM;
      this->link_state_ = LinkState::LINK_IDLE;
      return;
    }
    case TransactionKind::TRANSACTION_READ_SETPOINT_CONFIRM:
      address = SETPOINT_CANDIDATE_1C54_ADDRESS;
      break;
    case TransactionKind::TRANSACTION_WRITE_SETPOINT: {
      this->request_frame_ = protocol::FumisFrame::write(SETPOINT_CANDIDATE_1C54_ADDRESS, this->pending_setpoint_);
      this->write_array(this->request_frame_.bytes.data(), this->request_frame_.bytes.size());
      const auto flush_result = this->flush();
      if (flush_result != uart::UARTFlushResult::UART_FLUSH_RESULT_SUCCESS &&
          flush_result != uart::UARTFlushResult::UART_FLUSH_RESULT_ASSUMED_SUCCESS) {
        this->fail_transaction_("setpoint write flush failure", now);
        return;
      }
      ESP_LOGI(TAG, "Fumis setpoint write dispatched: requested %u; awaiting read-back", this->pending_setpoint_);
      this->active_transaction_ = TransactionKind::TRANSACTION_READ_SETPOINT_CONFIRM;
      this->link_state_ = LinkState::LINK_IDLE;
      return;
    }
    case TransactionKind::TRANSACTION_READ_ROOM_FAN_CONFIRM:
      address = ROOM_FAN_CANDIDATE_ADDRESS;
      break;
    case TransactionKind::TRANSACTION_WRITE_ROOM_FAN: {
      this->request_frame_ = protocol::FumisFrame::write(ROOM_FAN_CANDIDATE_ADDRESS, this->pending_room_fan_);
      this->write_array(this->request_frame_.bytes.data(), this->request_frame_.bytes.size());
      const auto flush_result = this->flush();
      if (flush_result != uart::UARTFlushResult::UART_FLUSH_RESULT_SUCCESS &&
          flush_result != uart::UARTFlushResult::UART_FLUSH_RESULT_ASSUMED_SUCCESS) {
        this->fail_transaction_("room fan write flush failure", now);
        return;
      }
      ESP_LOGI(TAG, "Fumis room fan write dispatched: requested %u; awaiting read-back", this->pending_room_fan_);
      this->active_transaction_ = TransactionKind::TRANSACTION_READ_ROOM_FAN_CONFIRM;
      this->link_state_ = LinkState::LINK_IDLE;
      return;
    }
    case TransactionKind::TRANSACTION_READ_STATUS_CONFIRM:
      address = STATUS_ADDRESS;
      break;
    case TransactionKind::TRANSACTION_WRITE_START:
    case TransactionKind::TRANSACTION_WRITE_STOP: {
      const uint8_t value = this->active_transaction_ == TransactionKind::TRANSACTION_WRITE_START ? 0x02 : 0x01;
      this->request_frame_ = protocol::FumisFrame::write(START_STOP_ADDRESS, value);
      this->write_array(this->request_frame_.bytes.data(), this->request_frame_.bytes.size());
      const auto flush_result = this->flush();
      if (flush_result != uart::UARTFlushResult::UART_FLUSH_RESULT_SUCCESS &&
          flush_result != uart::UARTFlushResult::UART_FLUSH_RESULT_ASSUMED_SUCCESS) {
        this->fail_transaction_("start/stop write flush failure", now);
        return;
      }
      ESP_LOGI(TAG, "Fumis start/stop write dispatched; awaiting status read-back");
      this->active_transaction_ = TransactionKind::TRANSACTION_READ_STATUS_CONFIRM;
      this->next_request_at_ = now + CLOCK_CONFIRM_SETTLE_MS;
      this->link_state_ = LinkState::LINK_IDLE;
      return;
    }
    case TransactionKind::TRANSACTION_READ_DATE_TIME_CONFIRM:
      address = DATE_TIME_ADDRESS;
      break;
    case TransactionKind::TRANSACTION_WRITE_DATE_TIME: {
      this->request_frame_ = protocol::FumisFrame::set_date_time(
          this->pending_clock_second_, this->pending_clock_minute_, this->pending_clock_hour_, this->pending_clock_weekday_,
          this->pending_clock_day_, this->pending_clock_month_, this->pending_clock_year_);
      this->write_array(this->request_frame_.bytes.data(), this->request_frame_.bytes.size());
      const auto flush_result = this->flush();
      if (flush_result != uart::UARTFlushResult::UART_FLUSH_RESULT_SUCCESS &&
          flush_result != uart::UARTFlushResult::UART_FLUSH_RESULT_ASSUMED_SUCCESS) {
        this->fail_transaction_("clock write flush failure", now);
        return;
      }
      ESP_LOGI(TAG, "Fumis clock write dispatched; awaiting read-back");
      this->active_transaction_ = TransactionKind::TRANSACTION_READ_DATE_TIME_CONFIRM;
      // The controller can publish its pre-write clock for the immediately following poll.
      // Delay only the independent confirmation read; never replay the date write.
      this->next_request_at_ = now + CLOCK_CONFIRM_SETTLE_MS;
      this->link_state_ = LinkState::LINK_IDLE;
      return;
    }
    case TransactionKind::TRANSACTION_READ_FANS:
      address = FANS_ADDRESS;
      break;
    case TransactionKind::TRANSACTION_READ_DPRESS_TARGET:
      address = DPRESS_TARGET_ADDRESS;
      break;
    case TransactionKind::TRANSACTION_READ_DPRESS_ACTUAL:
      address = DPRESS_ACTUAL_ADDRESS;
      break;
    case TransactionKind::TRANSACTION_READ_PELLET_QUANTITY_USED:
      address = PELLET_QUANTITY_USED_ADDRESS;
      break;
    case TransactionKind::TRANSACTION_READ_SETPOINT_CANDIDATE_1C33:
      address = SETPOINT_CANDIDATE_1C33_ADDRESS;
      break;
    case TransactionKind::TRANSACTION_READ_SETPOINT_CANDIDATE_1C54:
      address = SETPOINT_CANDIDATE_1C54_ADDRESS;
      break;
    case TransactionKind::TRANSACTION_READ_UI_CONFIG:
      address = UI_CONFIG_ADDRESS;
      break;
    case TransactionKind::TRANSACTION_READ_ROOM_FAN_CANDIDATE:
      address = ROOM_FAN_CANDIDATE_ADDRESS;
      break;
    case TransactionKind::TRANSACTION_READ_CHRONO_STATUS:
      address = CHRONO_STATUS_ADDRESS;
      break;
    case TransactionKind::TRANSACTION_READ_AUX_2066:
    case TransactionKind::TRANSACTION_READ_AUX_206E:
    case TransactionKind::TRANSACTION_READ_AUX_2076:
    case TransactionKind::TRANSACTION_READ_AUX_2082:
    case TransactionKind::TRANSACTION_READ_AUX_203C: {
      const uint8_t index = static_cast<uint8_t>(this->active_transaction_) -
                            static_cast<uint8_t>(TransactionKind::TRANSACTION_READ_AUX_2066);
      address = AUX_READ_ADDRESSES[index];
      break;
    }
    case TransactionKind::TRANSACTION_NONE:
      return;
  }

  this->request_frame_ = protocol::FumisFrame::read(address);
  this->write_array(this->request_frame_.bytes.data(), this->request_frame_.bytes.size());
  const auto flush_result = this->flush();
  if (flush_result == uart::UARTFlushResult::UART_FLUSH_RESULT_FAILED ||
      flush_result == uart::UARTFlushResult::UART_FLUSH_RESULT_TIMEOUT) {
    this->fail_transaction_("write flush failure", now);
    return;
  }
  this->link_state_ = LinkState::LINK_WAITING_RESPONSE;
  this->response_deadline_ = now + RESPONSE_TIMEOUT_MS;
}

bool PalazzettiComponent::has_power_control_capability_() const {
  return this->has_identity_ && this->has_ui_config_ && this->model_ == POWER_CAPABLE_MODEL &&
         this->version_ == POWER_CAPABLE_VERSION && this->core_ == POWER_CAPABLE_CORE && this->ui_config_ == 4;
}

command::Context PalazzettiComponent::command_context_(uint32_t now) const {
  return command::Context{.control_enabled = this->control_enabled_,
                          .connected = this->connected_,
                          .fresh = this->is_data_fresh(now),
                          .capability_known = this->has_power_control_capability_(),
                          .now = now};
}

void PalazzettiComponent::schedule_pending_command_(uint32_t now) {
  if (this->link_state_ != LinkState::LINK_IDLE || this->active_transaction_ != TransactionKind::TRANSACTION_NONE)
    return;
  const auto request = this->command_arbiter_.take(now);
  if (!request.has_value())
    return;
  if (request->kind == command::Kind::SET_POWER) {
    this->pending_power_ = request->value;
    this->pending_power_confirmation_ = true;
    this->active_transaction_ = TransactionKind::TRANSACTION_WRITE_POWER;
  } else if (request->kind == command::Kind::SET_SETPOINT) {
    this->pending_setpoint_ = request->value;
    this->pending_setpoint_confirmation_ = true;
    this->active_transaction_ = TransactionKind::TRANSACTION_WRITE_SETPOINT;
  } else if (request->kind == command::Kind::SET_ROOM_FAN) {
    this->pending_room_fan_ = request->value;
    this->pending_room_fan_confirmation_ = true;
    this->active_transaction_ = TransactionKind::TRANSACTION_WRITE_ROOM_FAN;
  } else if (request->kind == command::Kind::SYNC_CLOCK) {
    this->pending_clock_confirmation_ = true;
    this->active_transaction_ = TransactionKind::TRANSACTION_WRITE_DATE_TIME;
  } else if (request->kind == command::Kind::START || request->kind == command::Kind::STOP) {
    this->pending_status_before_ = this->last_status_;
    this->pending_start_command_ = request->kind == command::Kind::START;
    this->pending_start_stop_confirmation_ = true;
    this->active_transaction_ = request->kind == command::Kind::START ? TransactionKind::TRANSACTION_WRITE_START
                                                                         : TransactionKind::TRANSACTION_WRITE_STOP;
  }
}

void PalazzettiComponent::fail_transaction_(const char *reason, uint32_t now) {
  if (this->pending_power_confirmation_ || this->pending_setpoint_confirmation_ || this->pending_room_fan_confirmation_ ||
      this->pending_clock_confirmation_ || this->pending_start_stop_confirmation_)
    this->publish_command_result_("uncertain");
  // Commands are terminal on transport failure: no replay and no stale pending result.
  this->pending_power_confirmation_ = false;
  this->pending_setpoint_confirmation_ = false;
  this->pending_room_fan_confirmation_ = false;
  this->pending_clock_confirmation_ = false;
  this->pending_start_stop_confirmation_ = false;
  this->pending_start_command_ = false;
  ESP_LOGW(TAG, "Fumis %s", reason);
  this->consecutive_failures_++;
  this->active_transaction_ = TransactionKind::TRANSACTION_NONE;
  this->link_state_ = LinkState::LINK_BACKOFF;
  this->next_request_at_ = now + RETRY_BACKOFF_MS;
  this->status_set_warning();
  this->publish_connection_(false);
  if (this->communication_error_sensor_ != nullptr)
    this->communication_error_sensor_->publish_state(this->consecutive_failures_);
}

void PalazzettiComponent::publish_temperatures_(uint16_t temperature_5_raw) {
  const auto word_at = [this](uint8_t offset) {
    return static_cast<uint16_t>(this->pending_temperatures_[offset]) |
           (static_cast<uint16_t>(this->pending_temperatures_[offset + 1]) << 8);
  };
  const float t1 = static_cast<int16_t>(word_at(4)) / 10.0f;
  const float t2 = static_cast<int16_t>(word_at(6)) / 10.0f;
  const float t3 = static_cast<int16_t>(word_at(0));
  const float t4 = static_cast<int16_t>(word_at(2));
  const float t5 = static_cast<int16_t>(temperature_5_raw) / 10.0f;
  const std::array<float, 5> values{{t1, t2, t3, t4, t5}};
  this->temperatures_ = values;
  this->has_temperatures_ = true;
  for (uint8_t index = 0; index < this->temperature_sensors_.size(); index++) {
    if (this->temperature_sensors_[index] != nullptr)
      this->temperature_sensors_[index]->publish_state(values[index]);
  }
}

void PalazzettiComponent::publish_identity_(const protocol::FumisFrame &frame) {
  this->version_ = static_cast<uint16_t>(this->pending_identity_[4]) |
                   (static_cast<uint16_t>(this->pending_identity_[5]) << 8);
  this->model_ = static_cast<uint16_t>(this->pending_identity_[6]) |
                 (static_cast<uint16_t>(this->pending_identity_[7]) << 8);
  this->core_ = frame.word_at(1);
  this->has_identity_ = true;
  if (this->identity_text_sensor_ == nullptr)
    return;
  char value[44];
  snprintf(value, sizeof(value), "MOD=%u VER=%u CORE=%u", this->model_, this->version_, this->core_);
  this->identity_text_sensor_->publish_state(value);
}

void PalazzettiComponent::publish_date_time_(const protocol::FumisFrame &frame) {
  if (this->date_time_text_sensor_ == nullptr)
    return;
  const uint8_t second = frame.bytes[1];
  const uint8_t minute = frame.bytes[2];
  const uint8_t hour = frame.bytes[3];
  const uint8_t day = frame.bytes[5];
  const uint8_t month = frame.bytes[6];
  const uint16_t year = 2000U + frame.bytes[7];
  const uint8_t days_in_month[] = {0, 31, static_cast<uint8_t>((year % 4 == 0 && (year % 100 != 0 || year % 400 == 0)) ? 29 : 28),
                                   31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  if (year > 2099 || month == 0 || month > 12 || day == 0 || day > days_in_month[month] || hour > 23 || minute > 59 ||
      second > 59) {
    ESP_LOGW(TAG, "Fumis invalid clock payload");
    return;
  }
  // Keep room for the compiler's worst-case unsigned formatting plus NUL;
  // validated clock values themselves render as 19 bytes.
  char value[21];
  snprintf(value, sizeof(value), "%04u-%02u-%02u %02u:%02u:%02u", year, month, day, hour, minute, second);
  this->date_time_text_sensor_->publish_state(value);
}

void PalazzettiComponent::publish_power_(const protocol::FumisFrame &frame) {
  this->power_ = frame.bytes[1];
  this->has_power_ = true;
  if (this->power_sensor_ != nullptr)
    this->power_sensor_->publish_state(this->power_);
  if (this->power_control_number_ != nullptr)
    this->power_control_number_->publish_state(this->power_);
#ifdef USE_PALAZZETTI_CLIMATE
  if (this->climate_ != nullptr)
    this->climate_->update_power(this->power_);
#endif
}

void PalazzettiComponent::publish_fans_(const protocol::FumisFrame &frame) {
  this->fan_1_value_ = frame.word_at(1);
  this->fan_2_value_ = frame.word_at(3);
  this->fan_1_rpm_ = frame.word_at(5);
  this->has_fans_ = true;
  if (this->fan_1_value_sensor_ != nullptr)
    this->fan_1_value_sensor_->publish_state(this->fan_1_value_);
  if (this->fan_2_value_sensor_ != nullptr)
    this->fan_2_value_sensor_->publish_state(this->fan_2_value_);
  if (this->fan_1_rpm_sensor_ != nullptr)
    this->fan_1_rpm_sensor_->publish_state(this->fan_1_rpm_);
}

void PalazzettiComponent::publish_dpress_target_(const protocol::FumisFrame &frame) {
  if (this->dpress_target_sensor_ != nullptr)
    this->dpress_target_sensor_->publish_state(frame.word_at(1));
}

void PalazzettiComponent::publish_dpress_actual_(const protocol::FumisFrame &frame) {
  if (this->dpress_actual_sensor_ != nullptr)
    this->dpress_actual_sensor_->publish_state(static_cast<int16_t>(frame.word_at(1)));
}

void PalazzettiComponent::publish_pellet_quantity_used_raw_(const protocol::FumisFrame &frame) {
  this->pellet_quantity_used_ = frame.word_at(1);
  this->has_pellet_quantity_used_ = true;
  if (this->pellet_quantity_used_raw_sensor_ != nullptr)
    this->pellet_quantity_used_raw_sensor_->publish_state(frame.word_at(1));
}

void PalazzettiComponent::commit_success_() {
  this->last_communication_ms_ = App.get_loop_component_start_time();
  this->consecutive_failures_ = 0;
  this->status_clear_warning();
  this->publish_connection_(true);
  if (this->communication_error_sensor_ != nullptr)
    this->communication_error_sensor_->publish_state(0);
}

TransactionKind PalazzettiComponent::next_after_status_() const {
  if (this->has_identity_subscribers_())
    return TransactionKind::TRANSACTION_READ_IDENTITY_PRIMARY;
  return this->next_after_identity_();
}

TransactionKind PalazzettiComponent::next_after_identity_() const {
  if (this->has_date_time_subscribers_())
    return TransactionKind::TRANSACTION_READ_DATE_TIME;
  return this->next_after_date_time_();
}

TransactionKind PalazzettiComponent::next_after_date_time_() const {
  if (this->has_temperature_subscribers_())
    return TransactionKind::TRANSACTION_READ_TEMPERATURES_PRIMARY;
  return this->next_after_temperatures_();
}

TransactionKind PalazzettiComponent::next_after_temperatures_() const {
  if (this->power_sensor_ != nullptr)
    return TransactionKind::TRANSACTION_READ_POWER;
  return this->next_after_power_();
}

TransactionKind PalazzettiComponent::next_after_power_() const {
  return this->has_fan_subscribers_() ? TransactionKind::TRANSACTION_READ_FANS : this->next_after_fans_();
}

TransactionKind PalazzettiComponent::next_after_fans_() const {
  if (this->has_dpress_subscribers_())
    return TransactionKind::TRANSACTION_READ_DPRESS_TARGET;
  if (this->has_pellet_quantity_used_raw_subscribers_())
    return TransactionKind::TRANSACTION_READ_PELLET_QUANTITY_USED;
  return this->has_pellet_quantity_used_raw_subscribers_() ? TransactionKind::TRANSACTION_READ_PELLET_QUANTITY_USED
                                                        : TransactionKind::TRANSACTION_NONE;
}

TransactionKind PalazzettiComponent::next_auxiliary_read_(uint8_t after) const {
  for (uint8_t index = after; index < this->aux_raw_sensors_.size(); index++) {
    if (this->aux_raw_sensors_[index] != nullptr)
      return static_cast<TransactionKind>(static_cast<uint8_t>(TransactionKind::TRANSACTION_READ_AUX_2066) + index);
  }
  return TransactionKind::TRANSACTION_NONE;
}

bool PalazzettiComponent::has_identity_subscribers_() const {
  return this->identity_text_sensor_ != nullptr && !this->has_identity_;
}

bool PalazzettiComponent::has_date_time_subscribers_() const { return this->date_time_text_sensor_ != nullptr; }

bool PalazzettiComponent::has_temperature_subscribers_() const {
  for (const auto *sensor : this->temperature_sensors_) {
    if (sensor != nullptr)
      return true;
  }
  return false;
}

bool PalazzettiComponent::has_fan_subscribers_() const {
  return this->fan_1_value_sensor_ != nullptr || this->fan_2_value_sensor_ != nullptr ||
         this->fan_1_rpm_sensor_ != nullptr;
}

bool PalazzettiComponent::has_dpress_subscribers_() const {
  return this->dpress_target_sensor_ != nullptr || this->dpress_actual_sensor_ != nullptr;
}

bool PalazzettiComponent::has_pellet_quantity_used_raw_subscribers_() const {
  return this->pellet_quantity_used_raw_sensor_ != nullptr;
}

void PalazzettiComponent::publish_connection_(bool connected) {
  this->connected_ = connected;
  if (this->connected_binary_sensor_ != nullptr)
    this->connected_binary_sensor_->publish_state(connected);
}

void PalazzettiComponent::publish_cache_freshness_(uint32_t now) {
  if (this->data_fresh_binary_sensor_ == nullptr)
    return;
  const bool fresh = this->is_data_fresh(now);
  if (fresh == this->last_published_data_fresh_ && this->data_fresh_binary_sensor_->has_state())
    return;
  this->last_published_data_fresh_ = fresh;
  this->data_fresh_binary_sensor_->publish_state(fresh);
}

void PalazzettiComponent::publish_command_result_(const char *result) {
  this->last_command_result_ = result;
  if (this->command_result_text_sensor_ != nullptr)
    this->command_result_text_sensor_->publish_state(result);
}

void PalazzettiComponent::publish_status_(uint16_t status) {
  this->has_status_ = true;
  if (this->status_text_sensor_ != nullptr) {
    char value[8];
    snprintf(value, sizeof(value), "0x%04X", status);
    this->status_text_sensor_->publish_state(value);
  }
  if (this->status_detail_text_sensor_ != nullptr) {
    const char *detail = "Unknown status";
    switch (status) {
      case 0: detail = "Off"; break;
      case 1: detail = "Off (Chrono)"; break;
      case 2: detail = "Test fire"; break;
      case 3: detail = "Heat up"; break;
      case 4: detail = "Fuel ignition"; break;
      case 5: detail = "Ignition test"; break;
      case 6: detail = "Burning"; break;
      case 7: detail = "Burning (modulating)"; break;
      case 8: detail = "Burning (flue gas limit)"; break;
      case 9: detail = "Eco standby"; break;
      case 10: detail = "Fire stop"; break;
      case 11: detail = "Clean fire"; break;
      case 12: detail = "Cooling down"; break;
      case 17: detail = "Keep fire"; break;
      case 239: detail = "MFDoor alarm"; break;
      case 240: detail = "Fire error"; break;
      case 241: detail = "Chimney alarm"; break;
      case 243: detail = "Grate error"; break;
      case 244: detail = "NTC2 alarm"; break;
      case 245: detail = "NTC3 alarm"; break;
      case 246: detail = "TC2 alarm"; break;
      case 247: detail = "Door alarm"; break;
      case 248: detail = "Pressure alarm"; break;
      case 249: detail = "NTC1 alarm"; break;
      case 250: detail = "TC1 alarm"; break;
      case 252: detail = "Gas alarm"; break;
      case 253: detail = "No pellet alarm"; break;
      case 254: detail = "Configuration alarm"; break;
    }
    this->status_detail_text_sensor_->publish_state(detail);
  }
}

}  // namespace esphome::palazzetti
