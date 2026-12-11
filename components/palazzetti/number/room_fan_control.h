#pragma once

#include "esphome/components/number/number.h"
#include "esphome/core/helpers.h"

namespace esphome::palazzetti {
class PalazzettiComponent;
class RoomFanControlNumber final : public number::Number, public Parented<PalazzettiComponent> {
 protected:
  void control(float value) override;
};
}  // namespace esphome::palazzetti
