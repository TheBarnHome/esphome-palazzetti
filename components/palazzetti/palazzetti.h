#pragma once

#include <array>
#include <cstdint>

#include "esphome/components/binary_sensor/binary_sensor.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/components/text_sensor/text_sensor.h"
#include "esphome/components/uart/uart.h"
#include "esphome/core/component.h"

namespace esphome::palazzetti {

/** A single verified Fumis wire frame. */
struct FumisFrame {
  static constexpr uint8_t SIZE = 11;
  static constexpr uint8_t POLL = 0x00;
  static constexpr uint8_t READ = 0x02;
  static constexpr uint8_t RESPONSE = 0x02;

  std::array<uint8_t, SIZE> bytes{};

  bool valid() const;
  uint8_t checksum() const;
  uint16_t word_at(uint8_t offset) const;
  static FumisFrame read(uint16_t address);
};

enum class TransactionKind : uint8_t {
  TRANSACTION_NONE,
  TRANSACTION_READ_STATUS,
};

enum class LinkState : uint8_t {
  LINK_IDLE,
  LINK_WAITING_RESPONSE,
  LINK_BACKOFF,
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
  void set_connected_binary_sensor(binary_sensor::BinarySensor *sensor) { this->connected_binary_sensor_ = sensor; }
  void set_status_text_sensor(text_sensor::TextSensor *sensor) { this->status_text_sensor_ = sensor; }
  void set_communication_error_sensor(sensor::Sensor *sensor) { this->communication_error_sensor_ = sensor; }

 protected:
  static constexpr uint16_t STATUS_ADDRESS = 0x201C;
  static constexpr uint32_t RESPONSE_TIMEOUT_MS = 80;
  static constexpr uint32_t RETRY_BACKOFF_MS = 500;
  static constexpr uint32_t POLL_GUARD_MS = 2;
  static constexpr uint8_t MAX_RX_BUFFER = 44;

  void consume_byte_(uint8_t byte, uint32_t now);
  void handle_frame_(const FumisFrame &frame, uint32_t now);
  void start_status_read_(uint32_t now);
  void fail_transaction_(const char *reason, uint32_t now);
  void publish_connection_(bool connected);
  void publish_status_(uint16_t status);

  std::array<uint8_t, MAX_RX_BUFFER> rx_buffer_{};
  uint32_t response_deadline_{0};
  uint32_t next_request_at_{0};
  uint16_t last_status_{0};
  uint8_t rx_size_{0};
  uint8_t consecutive_failures_{0};
  TransactionKind active_transaction_{TransactionKind::TRANSACTION_NONE};
  LinkState link_state_{LinkState::LINK_IDLE};
  bool control_enabled_{false};
  bool connected_{false};

  binary_sensor::BinarySensor *connected_binary_sensor_{nullptr};
  text_sensor::TextSensor *status_text_sensor_{nullptr};
  sensor::Sensor *communication_error_sensor_{nullptr};
};

}  // namespace esphome::palazzetti
