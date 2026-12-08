#pragma once
#include "esphome/components/button/button.h"
namespace esphome::palazzetti {
class PalazzettiComponent;
class StartStopButton final : public button::Button {
 public:
  StartStopButton(PalazzettiComponent *parent, bool start) : parent_(parent), start_(start) {}
 protected:
  void press_action() override;
  PalazzettiComponent *parent_;
  bool start_;
};
}  // namespace esphome::palazzetti
