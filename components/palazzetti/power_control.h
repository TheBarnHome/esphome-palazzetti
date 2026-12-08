#pragma once

#include "esphome/components/number/number.h"

namespace esphome::palazzetti {

class PalazzettiComponent;

class PowerControlNumber final : public number::Number {
 public:
  void set_parent(PalazzettiComponent *parent) { this->parent_ = parent; }

 protected:
  void control(float value) override;
  PalazzettiComponent *parent_{nullptr};
};

}  // namespace esphome::palazzetti
