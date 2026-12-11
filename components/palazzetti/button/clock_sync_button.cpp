#include "clock_sync_button.h"
#include "../palazzetti.h"
#include "esphome/core/application.h"

namespace esphome::palazzetti {
void ClockSyncButton::press_action() {
  if (this->parent_ != nullptr)
    this->parent_->request_clock_sync(App.get_loop_component_start_time() + 5000);
}
}  // namespace esphome::palazzetti
