#pragma once

#include "esphome/core/helpers.h"
#include "esphome/components/button/button.h"
namespace esphome::palazzetti {
class PalazzettiComponent;
class StartStopButton final : public button::Button, public Parented<PalazzettiComponent> {
 public:
  StartStopButton(PalazzettiComponent *parent, bool start) : Parented(parent), start_(start) {}
 protected:
  void press_action() override;
  bool start_;
};
}  // namespace esphome::palazzetti
