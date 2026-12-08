#pragma once
#include <cmath>
#include "esphome/components/climate/climate.h"
namespace esphome::palazzetti {
class PalazzettiComponent;
class PalazzettiClimate final : public climate::Climate {
 public:
  explicit PalazzettiClimate(PalazzettiComponent *parent) : parent_(parent) { this->current_temperature = NAN; }
  void update_status(uint16_t status);
  void update_temperature(float temperature);
  void update_target(uint8_t target);
 protected:
  climate::ClimateTraits traits() override;
  void control(const climate::ClimateCall &call) override;
  PalazzettiComponent *parent_;
};
}  // namespace esphome::palazzetti
