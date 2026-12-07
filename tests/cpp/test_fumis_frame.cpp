#include <cassert>
#include <cstdint>
#include <vector>

#include "fumis_frame.h"

using esphome::palazzetti::protocol::FumisFrame;
using esphome::palazzetti::protocol::FumisFrameParser;

int main() {
  const auto request = FumisFrame::read(0x201C);
  assert(request.valid());
  assert(request.bytes[0] == FumisFrame::READ);
  assert(request.bytes[1] == 0x1C);
  assert(request.bytes[2] == 0x20);

  FumisFrameParser parser;
  std::vector<FumisFrame> frames;
  const auto capture = [&frames](const FumisFrame &frame) { frames.push_back(frame); };

  parser.feed(0xAA, capture);
  for (const uint8_t byte : request.bytes)
    parser.feed(byte, capture);
  assert(frames.size() == 1);
  assert(frames[0] == request);

  auto corrupt = request;
  corrupt.bytes[2] ^= 0x01;
  for (const uint8_t byte : corrupt.bytes)
    parser.feed(byte, capture);
  assert(frames.size() == 1);

  for (const uint8_t byte : request.bytes)
    parser.feed(byte, capture);
  assert(frames.size() == 2);
  assert(frames[1] == request);
  return 0;
}
