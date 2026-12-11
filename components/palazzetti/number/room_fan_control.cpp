#include "room_fan_control.h"
#include "../palazzetti.h"
#include "esphome/core/application.h"
namespace esphome::palazzetti { void RoomFanControlNumber::control(float value) { if (parent_ != nullptr) parent_->request_room_fan(static_cast<uint8_t>(value), App.get_loop_component_start_time() + 5000); } }