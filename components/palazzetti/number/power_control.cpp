#include "power_control.h"

#include "../palazzetti.h"
#include "esphome/core/application.h"
#include "esphome/core/log.h"

namespace esphome::palazzetti {

ESPHOME_LOG_TAG(TAG, "palazzetti.power");

void PowerControlNumber::control(float value) {
  if (this->parent_ == nullptr)
    return;
  const auto power = static_cast<uint8_t>(value);
  const auto rejection = this->parent_->request_power(power, App.get_loop_component_start_time() + 5000);
  if (rejection != command::Rejection::ACCEPTED)
    ESP_LOGW(TAG, "Power request rejected (%u)", static_cast<uint8_t>(rejection));
}

}  // namespace esphome::palazzetti
