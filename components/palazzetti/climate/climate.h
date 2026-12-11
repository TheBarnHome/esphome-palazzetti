#pragma once

#include "esphome/core/helpers.h"
#include <cmath>
#include "esphome/components/climate/climate.h"
namespace esphome::palazzetti {
class PalazzettiComponent;
class PalazzettiClimate final : public climate::Climate, public Parented<PalazzettiComponent> {
 public:
  explicit PalazzettiClimate(PalazzettiComponent *parent) : Parented(parent) {
    this->current_temperature = NAN;
    this->set_supported_custom_presets({"Power 1", "Power 2", "Power 3", "Power 4", "Power 5"});
  }
  void update_status(uint16_t status);
  void update_temperature(float temperature);
  void update_target(uint8_t target);
  void update_power(uint8_t power);
 protected:
  climate::ClimateTraits traits() override;
  void control(const climate::ClimateCall &call) override;
};
}  // namespace esphome::palazzetti
