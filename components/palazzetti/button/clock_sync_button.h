#pragma once

#include "esphome/core/helpers.h"

#include "esphome/components/button/button.h"

namespace esphome::palazzetti {
class PalazzettiComponent;
class ClockSyncButton final : public button::Button, public Parented<PalazzettiComponent> {
 public:
  explicit ClockSyncButton(PalazzettiComponent *parent) : Parented(parent) {}
 protected:
  void press_action() override;
};
}  // namespace esphome::palazzetti
