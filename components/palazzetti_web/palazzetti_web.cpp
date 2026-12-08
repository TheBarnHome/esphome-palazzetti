#include "palazzetti_web.h"

#if defined(USE_NETWORK) && !defined(USE_ZEPHYR) && !defined(USE_HOST)
#include <cstdio>

#include "esphome/core/application.h"

namespace esphome::palazzetti_web {

static constexpr char ROOT_PATH[] = "/palazzetti";
static constexpr char STATE_PATH[] = "/palazzetti/state";

bool PalazzettiWeb::is_path_(AsyncWebServerRequest *request, const char *path) const {
#ifdef USE_ESP32
  char url[AsyncWebServerRequest::URL_BUF_SIZE];
  return request->url_to(url) == path;
#else
  return request->url() == path;
#endif
}

bool PalazzettiWeb::canHandle(AsyncWebServerRequest *request) const {
  return request->method() == HTTP_GET &&
         (this->is_path_(request, ROOT_PATH) || this->is_path_(request, STATE_PATH));
}

void PalazzettiWeb::setup() {
  this->base_->init();
  // Do not use add_handler_without_auth(): this route must retain the shared
  // web-server origin and authentication middleware.
  this->base_->add_handler(this);
}

void PalazzettiWeb::handleRequest(AsyncWebServerRequest *request) {
  if (this->is_path_(request, STATE_PATH)) {
    this->send_state_(request);
    return;
  }
  this->send_page_(request);
}

void PalazzettiWeb::send_page_(AsyncWebServerRequest *request) {
  auto *stream = request->beginResponseStream("text/html; charset=utf-8");
  stream->print(ESPHOME_F("<!doctype html><html lang="));
  stream->print(this->french_ ? ESPHOME_F("fr") : ESPHOME_F("en"));
  stream->print(ESPHOME_F("><meta name=viewport content='width=device-width,initial-scale=1'><title>Palazzetti</title>"
                         "<style>body{font:16px system-ui;margin:2rem;max-width:38rem;color:#222;background:#fafafa}"
                         "@media(prefers-color-scheme:dark){body{color:#eee;background:#151515}}"
                         ".card{padding:1rem;border:1px solid #8886;border-radius:.7rem;margin:.8rem 0}"
                         ".bad{color:#c22;font-weight:600}.grid{display:grid;grid-template-columns:1fr auto;gap:.5rem}</style>"
                         "<h1>Palazzetti</h1><p id=communication></p><section class=card><div class=grid>"));
  stream->print(this->french_ ? ESPHOME_F("<span>État brut</span><b id=status>—</b><span>Puissance</span><b id=power>—</b>"
                                         "<span>Ventilateur 1</span><b id=fan>—</b><span>Identité</span><b id=identity>—</b>")
                              : ESPHOME_F("<span>Raw status</span><b id=status>—</b><span>Power</span><b id=power>—</b>"
                                         "<span>Fan 1</span><b id=fan>—</b><span>Identity</span><b id=identity>—</b>"));
  stream->print(ESPHOME_F("</div></section><section class=card><div class=grid id=temperatures></div></section>"
                         "<p><small>Read-only pre-alpha dashboard. It sends no stove command.</small></p>"
                         "<script>const q=id=>document.getElementById(id);function value(v){return v===null?'—':v}"
                         "async function refresh(){try{let s=await fetch('/palazzetti/state',{cache:'no-store'});let d=await s.json();"
                         "q('communication').textContent=d.fresh?'Communication confirmed':(d.connected?'Cached data is stale':'Communication unavailable');"
                         "q('communication').className=d.fresh?'':'bad';q('status').textContent=value(d.status);"
                         "q('power').textContent=value(d.power);q('fan').textContent=d.fan1rpm===null?'—':d.fan1rpm+' rpm';"
                         "q('identity').textContent=d.model===null?'—':'MOD='+d.model+' VER='+d.version+' CORE='+d.core;"
                         "q('temperatures').innerHTML=(d.temperatures||[]).map((v,i)=>'<span>T'+(i+1)+'</span><b>'+value(v)+(v===null?'':' °C')+'</b>').join('');"
                         "}catch(e){q('communication').textContent='Dashboard data unavailable';q('communication').className='bad'}}"
                         "refresh();setInterval(refresh,5000)</script>"));
  request->send(stream);
}

void PalazzettiWeb::send_state_(AsyncWebServerRequest *request) {
  auto *stream = request->beginResponseStream("application/json; charset=utf-8");
  stream->print(ESPHOME_F("{\"connected\":"));
  stream->print(this->stove_->is_connected() ? ESPHOME_F("true") : ESPHOME_F("false"));
  stream->print(ESPHOME_F(",\"fresh\":"));
  stream->print(this->stove_->is_data_fresh(App.get_loop_component_start_time()) ? ESPHOME_F("true")
                                                                               : ESPHOME_F("false"));
  stream->print(ESPHOME_F(",\"lastCommunicationMs\":"));
  stream->print(this->stove_->get_last_communication_ms());
  stream->print(ESPHOME_F(",\"status\":"));
  if (this->stove_->has_status()) {
    char status[8];
    snprintf(status, sizeof(status), "0x%04X", this->stove_->get_status());
    stream->print(ESPHOME_F("\""));
    stream->print(status);
    stream->print(ESPHOME_F("\""));
  } else {
    stream->print(ESPHOME_F("null"));
  }
  stream->print(ESPHOME_F(",\"model\":"));
  if (this->stove_->has_identity())
    stream->print(this->stove_->get_model());
  else
    stream->print(ESPHOME_F("null"));
  stream->print(ESPHOME_F(",\"version\":"));
  if (this->stove_->has_identity())
    stream->print(this->stove_->get_version());
  else
    stream->print(ESPHOME_F("null"));
  stream->print(ESPHOME_F(",\"core\":"));
  if (this->stove_->has_identity())
    stream->print(this->stove_->get_core());
  else
    stream->print(ESPHOME_F("null"));
  stream->print(ESPHOME_F(",\"power\":"));
  if (this->stove_->has_power())
    stream->print(this->stove_->get_power());
  else
    stream->print(ESPHOME_F("null"));
  stream->print(ESPHOME_F(",\"fan1rpm\":"));
  if (this->stove_->has_fans())
    stream->print(this->stove_->get_fan_1_rpm());
  else
    stream->print(ESPHOME_F("null"));
  stream->print(ESPHOME_F(",\"temperatures\": ["));
  if (this->stove_->has_temperatures()) {
    const auto &temperatures = this->stove_->get_temperatures();
    for (uint8_t index = 0; index < temperatures.size(); index++) {
      if (index != 0)
        stream->print(',');
      stream->print(temperatures[index]);
    }
  }
  stream->print(ESPHOME_F("]}"));
  request->send(stream);
}

}  // namespace esphome::palazzetti_web
#endif  // USE_NETWORK && !USE_ZEPHYR && !USE_HOST
