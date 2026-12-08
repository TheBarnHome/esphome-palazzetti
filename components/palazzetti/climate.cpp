#include "climate.h"
#include "palazzetti.h"
#include "esphome/core/application.h"
namespace esphome::palazzetti {
climate::ClimateTraits PalazzettiClimate::traits() {
  climate::ClimateTraits traits;
  traits.set_supported_modes({climate::CLIMATE_MODE_OFF, climate::CLIMATE_MODE_HEAT});
  traits.set_visual_min_temperature(30);
  traits.set_visual_max_temperature(80);
  traits.set_visual_temperature_step(1.0f);
  return traits;
}
void PalazzettiClimate::control(const climate::ClimateCall &call) {
  const uint32_t expiry = App.get_loop_component_start_time() + 5000;
  if (call.get_target_temperature().has_value())
    this->parent_->request_setpoint(static_cast<uint8_t>(*call.get_target_temperature()), expiry);
  if (call.get_mode().has_value()) {
    if (*call.get_mode() == climate::CLIMATE_MODE_HEAT)
      this->parent_->request_start(expiry);
    else if (*call.get_mode() == climate::CLIMATE_MODE_OFF)
      this->parent_->request_stop(expiry);
  }
}
void PalazzettiClimate::update_status(uint16_t status) {
  this->mode = (status == 0 || status == 1) ? climate::CLIMATE_MODE_OFF : climate::CLIMATE_MODE_HEAT;
  this->action = (status == 0 || status == 1) ? climate::CLIMATE_ACTION_OFF : climate::CLIMATE_ACTION_HEATING;
  this->publish_state();
}
void PalazzettiClimate::update_temperature(float temperature) { this->current_temperature = temperature; this->publish_state(); }
void PalazzettiClimate::update_target(uint8_t target) { this->target_temperature = target; this->publish_state(); }
}  // namespace esphome::palazzetti
