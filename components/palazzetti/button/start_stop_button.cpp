#include "start_stop_button.h"
#include "../palazzetti.h"
#include "esphome/core/application.h"
namespace esphome::palazzetti {
void StartStopButton::press_action() {
  if (this->parent_ == nullptr) return;
  if (this->start_) this->parent_->request_start(App.get_loop_component_start_time() + 5000);
  else this->parent_->request_stop(App.get_loop_component_start_time() + 5000);
}
}  // namespace esphome::palazzetti
