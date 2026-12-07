#include "palazzetti.h"

#include <algorithm>
#include <cstring>

#include "esphome/core/application.h"
#include "esphome/core/log.h"

namespace esphome::palazzetti {

ESPHOME_LOG_TAG(TAG, "palazzetti");

bool FumisFrame::valid() const { return this->checksum() == this->bytes[SIZE - 1]; }

uint8_t FumisFrame::checksum() const {
  uint8_t sum = 0;
  for (uint8_t index = 0; index < SIZE - 1; index++)
    sum += this->bytes[index];
  return sum;
}

uint16_t FumisFrame::word_at(uint8_t offset) const {
  return static_cast<uint16_t>(this->bytes[offset]) | (static_cast<uint16_t>(this->bytes[offset + 1]) << 8);
}

FumisFrame FumisFrame::read(uint16_t address) {
  FumisFrame frame;
  frame.bytes[0] = READ;
  frame.bytes[1] = address & 0xFF;
  frame.bytes[2] = address >> 8;
  frame.bytes[SIZE - 1] = frame.checksum();
  return frame;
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
  uint8_t byte;
  while (this->read_byte(&byte))
    this->consume_byte_(byte, now);

  if (this->link_state_ == LinkState::LINK_WAITING_RESPONSE && now >= this->response_deadline_)
    this->fail_transaction_("response timeout", now);

  if (this->link_state_ == LinkState::LINK_BACKOFF && now >= this->next_request_at_)
    this->link_state_ = LinkState::LINK_IDLE;
}

void PalazzettiComponent::consume_byte_(uint8_t byte, uint32_t now) {
  if (this->rx_size_ == this->rx_buffer_.size()) {
    std::memmove(this->rx_buffer_.data(), this->rx_buffer_.data() + 1, this->rx_buffer_.size() - 1);
    this->rx_size_--;
  }
  this->rx_buffer_[this->rx_size_++] = byte;

  while (this->rx_size_ >= FumisFrame::SIZE) {
    FumisFrame frame;
    std::copy_n(this->rx_buffer_.begin(), FumisFrame::SIZE, frame.bytes.begin());
    if (frame.valid()) {
      this->handle_frame_(frame, now);
      std::memmove(this->rx_buffer_.data(), this->rx_buffer_.data() + FumisFrame::SIZE,
                   this->rx_size_ - FumisFrame::SIZE);
      this->rx_size_ -= FumisFrame::SIZE;
      continue;
    }
    std::memmove(this->rx_buffer_.data(), this->rx_buffer_.data() + 1, this->rx_size_ - 1);
    this->rx_size_--;
  }
}

void PalazzettiComponent::handle_frame_(const FumisFrame &frame, uint32_t now) {
  if (frame.bytes[0] == FumisFrame::POLL && this->link_state_ == LinkState::LINK_IDLE &&
      this->active_transaction_ == TransactionKind::TRANSACTION_READ_STATUS && now >= this->next_request_at_) {
    this->set_timeout(POLL_GUARD_MS, [this]() { this->start_status_read_(App.get_loop_component_start_time()); });
    return;
  }

  if (frame.bytes[0] != FumisFrame::RESPONSE || this->link_state_ != LinkState::LINK_WAITING_RESPONSE)
    return;

  if (this->active_transaction_ == TransactionKind::TRANSACTION_READ_STATUS) {
    this->last_status_ = frame.word_at(1);
    this->publish_status_(this->last_status_);
    this->active_transaction_ = TransactionKind::TRANSACTION_NONE;
    this->link_state_ = LinkState::LINK_IDLE;
    this->consecutive_failures_ = 0;
    this->status_clear_warning();
    this->publish_connection_(true);
  }
}

void PalazzettiComponent::start_status_read_(uint32_t now) {
  if (this->link_state_ != LinkState::LINK_IDLE || this->active_transaction_ != TransactionKind::TRANSACTION_READ_STATUS)
    return;
  const FumisFrame request = FumisFrame::read(STATUS_ADDRESS);
  this->write_array(request.bytes.data(), request.bytes.size());
  this->link_state_ = LinkState::LINK_WAITING_RESPONSE;
  this->response_deadline_ = now + RESPONSE_TIMEOUT_MS;
}

void PalazzettiComponent::fail_transaction_(const char *reason, uint32_t now) {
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

void PalazzettiComponent::publish_connection_(bool connected) {
  this->connected_ = connected;
  if (this->connected_binary_sensor_ != nullptr)
    this->connected_binary_sensor_->publish_state(connected);
}

void PalazzettiComponent::publish_status_(uint16_t status) {
  if (this->status_text_sensor_ != nullptr) {
    char value[8];
    snprintf(value, sizeof(value), "0x%04X", status);
    this->status_text_sensor_->publish_state(value);
  }
}

}  // namespace esphome::palazzetti
