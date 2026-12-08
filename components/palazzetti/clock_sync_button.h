#pragma once

#include "esphome/components/button/button.h"

namespace esphome::palazzetti {
class PalazzettiComponent;
class ClockSyncButton final : public button::Button {
 public:
  explicit ClockSyncButton(PalazzettiComponent *parent) : parent_(parent) {}
 protected:
  void press_action() override;
  PalazzettiComponent *parent_;
};
}  // namespace esphome::palazzetti
