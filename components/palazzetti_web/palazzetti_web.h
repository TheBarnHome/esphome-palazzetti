#pragma once

#include "esphome/core/defines.h"

#if defined(USE_NETWORK) && !defined(USE_ZEPHYR) && !defined(USE_HOST)
#include "esphome/components/palazzetti/palazzetti.h"
#include "esphome/components/web_server_base/web_server_base.h"
#include "esphome/core/component.h"

namespace esphome::palazzetti_web {

/**
 * Read-only local dashboard.
 *
 * Every route is registered through WebServerBase::add_handler(), so configured
 * ESPHome authentication and origin policy apply. This component has no command
 * endpoint and never accesses UART itself.
 */
class PalazzettiWeb final : public AsyncWebHandler, public Component {
 public:
  PalazzettiWeb(palazzetti::PalazzettiComponent *stove, web_server_base::WebServerBase *base)
      : stove_(stove), base_(base) {}

  void set_french(bool french) { this->french_ = french; }
  bool canHandle(AsyncWebServerRequest *request) const override;
  void handleRequest(AsyncWebServerRequest *request) override;
  void setup() override;
  float get_setup_priority() const override { return setup_priority::WIFI - 1.0f; }

 protected:
  bool is_path_(AsyncWebServerRequest *request, const char *path) const;
  void send_page_(AsyncWebServerRequest *request);
  void send_state_(AsyncWebServerRequest *request);

  palazzetti::PalazzettiComponent *stove_;
  web_server_base::WebServerBase *base_;
  bool french_{false};
};

}  // namespace esphome::palazzetti_web
#endif  // USE_NETWORK && !USE_ZEPHYR && !USE_HOST
