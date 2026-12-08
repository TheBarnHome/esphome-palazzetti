#pragma once

#include "esphome/core/defines.h"

#if defined(USE_NETWORK) && !defined(USE_ZEPHYR) && !defined(USE_HOST)
#include "esphome/components/palazzetti/palazzetti.h"
#include "esphome/components/web_server_base/web_server_base.h"
#include "esphome/core/component.h"

namespace esphome::palazzetti_web {

/**
 * Local dashboard with a fixed, guarded command allowlist.
 *
 * Every route uses WebServerBase::add_handler(): origin policy always applies,
 * and configured ESPHome authentication applies when enabled. The dashboard
 * delegates to guarded parent requests and never accesses UART itself.
 */
class PalazzettiWeb final : public AsyncWebHandler, public Component {
 public:
  PalazzettiWeb(palazzetti::PalazzettiComponent *stove, web_server_base::WebServerBase *base)
      : stove_(stove), base_(base) {}

  void set_french(bool french) { this->french_ = french; }
  void set_show_room_fan(bool show_room_fan) { this->show_room_fan_ = show_room_fan; }
  bool canHandle(AsyncWebServerRequest *request) const override;
  void handleRequest(AsyncWebServerRequest *request) override;
  void setup() override;
  // Register before the built-in web_server handler so the dashboard owns `/`.
  float get_setup_priority() const override { return setup_priority::WIFI - 0.5f; }

 protected:
  bool is_path_(AsyncWebServerRequest *request, const char *path) const;
  void send_page_(AsyncWebServerRequest *request);
  void send_state_(AsyncWebServerRequest *request);
  void handle_control_(AsyncWebServerRequest *request);

  palazzetti::PalazzettiComponent *stove_;
  web_server_base::WebServerBase *base_;
  bool french_{false};
  bool show_room_fan_{false};
  uint32_t last_command_request_ms_{0};
  bool has_dashboard_command_{false};
};

}  // namespace esphome::palazzetti_web
#endif  // USE_NETWORK && !USE_ZEPHYR && !USE_HOST
