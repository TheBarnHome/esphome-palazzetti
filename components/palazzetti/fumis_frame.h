#pragma once

#include <array>
#include <cstdint>
#include <cstring>

namespace esphome::palazzetti::protocol {

/** Fixed-size Fumis wire frame with an additive checksum. */
struct FumisFrame {
  static constexpr uint8_t SIZE = 11;
  static constexpr uint8_t POLL = 0x00;
  static constexpr uint8_t WRITE = 0x01;
  static constexpr uint8_t READ = 0x02;
  static constexpr uint8_t RESPONSE = 0x02;
  static constexpr uint8_t SET_DATE_TIME = 0x06;

  std::array<uint8_t, SIZE> bytes{};

  bool valid() const { return this->checksum() == this->bytes[SIZE - 1]; }

  uint8_t checksum() const {
    uint8_t sum = 0;
    for (uint8_t index = 0; index < SIZE - 1; index++)
      sum += this->bytes[index];
    return sum;
  }

  uint16_t word_at(uint8_t offset) const {
    return static_cast<uint16_t>(this->bytes[offset]) | (static_cast<uint16_t>(this->bytes[offset + 1]) << 8);
  }

  bool operator==(const FumisFrame &other) const { return this->bytes == other.bytes; }

  static FumisFrame read(uint16_t address) {
    FumisFrame frame;
    frame.bytes[0] = READ;
    frame.bytes[1] = address & 0xFF;
    frame.bytes[2] = address >> 8;
    frame.bytes[SIZE - 1] = frame.checksum();
    return frame;
  }

  static FumisFrame write(uint16_t address, uint8_t value) {
    FumisFrame frame;
    frame.bytes[0] = WRITE;
    frame.bytes[1] = address & 0xFF;
    frame.bytes[2] = address >> 8;
    frame.bytes[3] = value;
    frame.bytes[SIZE - 1] = frame.checksum();
    return frame;
  }

  static FumisFrame set_date_time(uint8_t second, uint8_t minute, uint8_t hour, uint8_t week_day, uint8_t day,
                                  uint8_t month, uint8_t year_since_2000) {
    FumisFrame frame;
    frame.bytes[0] = SET_DATE_TIME;
    frame.bytes[1] = second;
    frame.bytes[2] = minute;
    frame.bytes[3] = hour;
    frame.bytes[4] = week_day;
    frame.bytes[5] = day;
    frame.bytes[6] = month;
    frame.bytes[7] = year_since_2000;
    frame.bytes[SIZE - 1] = frame.checksum();
    return frame;
  }
};

/** Sliding fixed-frame parser with bounded storage and no allocation. */
class FumisFrameParser {
 public:
  template<typename F> void feed(uint8_t byte, F &&on_frame) {
    if (this->size_ == this->buffer_.size()) {
      std::memmove(this->buffer_.data(), this->buffer_.data() + 1, this->buffer_.size() - 1);
      this->size_--;
    }
    this->buffer_[this->size_++] = byte;

    while (this->size_ >= FumisFrame::SIZE) {
      FumisFrame frame;
      std::memcpy(frame.bytes.data(), this->buffer_.data(), FumisFrame::SIZE);
      if (frame.valid()) {
        on_frame(frame);
        this->discard_(FumisFrame::SIZE);
      } else {
        this->discard_(1);
      }
    }
  }

  void clear() { this->size_ = 0; }

 protected:
  static constexpr uint8_t MAX_BUFFER = FumisFrame::SIZE * 4;

  void discard_(uint8_t count) {
    std::memmove(this->buffer_.data(), this->buffer_.data() + count, this->size_ - count);
    this->size_ -= count;
  }

  std::array<uint8_t, MAX_BUFFER> buffer_{};
  uint8_t size_{0};
};

}  // namespace esphome::palazzetti::protocol
