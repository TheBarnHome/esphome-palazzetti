#pragma once

#include "esphome/core/helpers.h"

#include "esphome/components/number/number.h"

namespace esphome::palazzetti {
class PalazzettiComponent;
class SetpointControlNumber final : public number::Number, public Parented<PalazzettiComponent> {
 protected:
  void control(float value) override;
};
}  // namespace esphome::palazzetti
