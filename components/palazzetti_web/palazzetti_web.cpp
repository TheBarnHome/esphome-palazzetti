#include "palazzetti_web.h"

#if defined(USE_NETWORK) && !defined(USE_ZEPHYR) && !defined(USE_HOST)
#include <cstdio>
#include <cstdlib>

#include "esphome/core/application.h"
#include "esphome/core/progmem.h"

namespace esphome::palazzetti_web {

static constexpr char ROOT_PATH[] = "/";
static constexpr char DASHBOARD_PATH[] = "/palazzetti";
static constexpr char STATE_PATH[] = "/palazzetti/state";
static constexpr char CONTROL_PATH[] = "/palazzetti/control";

bool PalazzettiWeb::is_path_(AsyncWebServerRequest *request, const char *path) const {
#ifdef USE_ESP32
  char url[AsyncWebServerRequest::URL_BUF_SIZE];
  return request->url_to(url) == path;
#else
  return request->url() == path;
#endif
}

bool PalazzettiWeb::canHandle(AsyncWebServerRequest *request) const {
  return (request->method() == HTTP_GET &&
          (this->is_path_(request, ROOT_PATH) || this->is_path_(request, DASHBOARD_PATH) ||
           this->is_path_(request, STATE_PATH))) ||
         (request->method() == HTTP_POST && this->is_path_(request, CONTROL_PATH));
}

void PalazzettiWeb::setup() {
  this->base_->init();
  // Keep the shared origin guard. Authentication is enforced by WebServerBase
  // only when web_server.auth is configured.
  this->base_->add_handler(this);
}

void PalazzettiWeb::handleRequest(AsyncWebServerRequest *request) {
  if (request->method() == HTTP_POST) {
    this->handle_control_(request);
    return;
  }
  if (this->is_path_(request, STATE_PATH)) {
    this->send_state_(request);
    return;
  }
  this->send_page_(request);
}

void PalazzettiWeb::handle_control_(AsyncWebServerRequest *request) {
  const auto action = request->arg("action");
  uint8_t command = 0;
  uint8_t value = 0;
  if (action == "power")
    command = 1;
  else if (action == "setpoint")
    command = 2;
  else if (action == "room_fan")
    command = 3;
  else if (action == "start")
    command = 4;
  else if (action == "stop")
    command = 5;
  else {
    request->send(400, ESPHOME_F("application/json"), ESPHOME_F("{\"error\":\"unsupported action\"}"));
    return;
  }

  if (command == 3 && !this->show_room_fan_) {
    request->send(403, ESPHOME_F("application/json"), ESPHOME_F("{\"error\":\"room fan unavailable\"}"));
    return;
  }

  if (command <= 3) {
    if (!request->hasArg("value")) {
      request->send(400, ESPHOME_F("application/json"), ESPHOME_F("{\"error\":\"value required\"}"));
      return;
    }
    const auto raw_value = request->arg("value");
    char *end = nullptr;
    const long parsed = strtol(raw_value.c_str(), &end, 10);
    if (end == raw_value.c_str() || *end != '\0') {
      request->send(400, ESPHOME_F("application/json"), ESPHOME_F("{\"error\":\"invalid value\"}"));
      return;
    }
    const bool valid = (command == 1 && parsed >= 1 && parsed <= 5) ||
                       (command == 2 && parsed >= 30 && parsed <= 80) ||
                       (command == 3 && parsed >= 0 && parsed <= 7);
    if (!valid) {
      request->send(400, ESPHOME_F("application/json"), ESPHOME_F("{\"error\":\"value out of range\"}"));
      return;
    }
    value = static_cast<uint8_t>(parsed);
  }

  if (!this->stove_->is_control_enabled()) {
    request->send(403, ESPHOME_F("application/json"), ESPHOME_F("{\"error\":\"controls disabled\"}"));
    return;
  }
  const uint32_t now = App.get_loop_component_start_time();
  if (this->has_dashboard_command_ && now - this->last_command_request_ms_ < 1000) {
    request->send(429, ESPHOME_F("application/json"), ESPHOME_F("{\"error\":\"rate limited\"}"));
    return;
  }
  this->last_command_request_ms_ = now;
  this->has_dashboard_command_ = true;
  this->defer([this, command, value]() {
    const uint32_t expires_at = App.get_loop_component_start_time() + 5000;
    switch (command) {
      case 1: this->stove_->request_power(value, expires_at); break;
      case 2: this->stove_->request_setpoint(value, expires_at); break;
      case 3: this->stove_->request_room_fan(value, expires_at); break;
      case 4: this->stove_->request_start(expires_at); break;
      case 5: this->stove_->request_stop(expires_at); break;
    }
  });
  request->send(202, ESPHOME_F("application/json"), ESPHOME_F("{\"queued\":true}"));
}

void PalazzettiWeb::send_page_(AsyncWebServerRequest *request) {
  static const char PAGE[] PROGMEM = R"HTML(<!doctype html><html lang='fr'><head><meta name='viewport' content='width=device-width,initial-scale=1'><meta name='theme-color' content='#101827'>
<title>Palazzetti · Hydro 16</title><style>
:root{color-scheme:dark;--bg:#0b1220;--card:#151f30;--line:#ffffff16;--muted:#93a4ba;--text:#f4f7fb;--accent:#ff9b55;--green:#47d7a1;--red:#ff6677}
*{box-sizing:border-box}[hidden]{display:none!important}body{margin:0;background:radial-gradient(ellipse at 50% -20%,#263650 0,transparent 55%),var(--bg);color:var(--text);font:15px/1.45 system-ui,-apple-system,Segoe UI,sans-serif;min-height:100vh}
main{max-width:980px;margin:auto;padding:28px 20px 44px}.top{display:flex;align-items:center;justify-content:space-between;gap:12px;margin-bottom:22px}.brand{display:flex;align-items:center;gap:13px}.logo{width:44px;height:44px;border-radius:15px;background:linear-gradient(145deg,#ffb36b,#e36c36);display:grid;place-items:center;color:#29170d;font-size:23px;font-weight:800;box-shadow:0 8px 24px #f1844c38}.brand h1{font-size:19px;letter-spacing:.01em;margin:0}.brand p{margin:2px 0 0;color:var(--muted);font-size:12px}.status{border:1px solid var(--line);border-radius:999px;padding:8px 12px;color:var(--muted);font-size:12px;display:flex;align-items:center;gap:8px;background:#ffffff08}.dot{width:8px;height:8px;border-radius:50%;background:var(--red)}.dot.online{background:var(--green);box-shadow:0 0 12px #47d7a177}
.hero{display:grid;grid-template-columns:1.15fr .85fr;gap:14px}.card{background:linear-gradient(145deg,#192538,#121b2a);border:1px solid var(--line);border-radius:22px;padding:22px;box-shadow:0 18px 48px #0002}.thermostat{min-height:278px;position:relative;overflow:hidden}.thermostat:after{content:'';position:absolute;width:220px;height:220px;border-radius:50%;right:-75px;top:-95px;background:#ff98500d;pointer-events:none}.eyebrow{font-size:11px;letter-spacing:.13em;color:var(--muted);font-weight:700;text-transform:uppercase}.setpoint{display:flex;align-items:flex-start;gap:6px;margin:12px 0 0}.setpoint strong{font-size:76px;line-height:1;font-weight:650;letter-spacing:-.06em}.setpoint span{font-size:23px;color:var(--muted);padding-top:7px}.caption{color:var(--muted);font-size:13px}.stepper{display:flex;align-items:center;gap:10px;margin-top:22px}.circle{width:42px;height:42px;border-radius:14px;border:1px solid var(--line);background:#ffffff0b;color:var(--text);font-size:23px;cursor:pointer}.circle:hover,.tile:hover{border-color:#ff9b5588;background:#ff9b5514}.step-label{font-size:12px;color:var(--muted);padding-left:4px}.hero-side{display:flex;flex-direction:column;justify-content:space-between;gap:14px}.burn{display:flex;align-items:center;gap:13px}.flame{width:48px;height:48px;border-radius:16px;background:#ff9b5518;color:var(--accent);display:grid;place-items:center;font-size:24px}.burn strong{display:block;font-size:18px}.burn small{color:var(--muted)}.mini{display:grid;grid-template-columns:1fr 1fr;gap:10px}.mini>div{padding:13px;background:#ffffff07;border:1px solid var(--line);border-radius:15px}.mini span{display:block;color:var(--muted);font-size:11px}.mini b{font-size:18px;display:block;margin-top:4px}.section-title{font-size:13px;font-weight:700;margin:23px 2px 10px;color:#d9e3ef}.controls{display:grid;grid-template-columns:repeat(auto-fit,minmax(300px,1fr));gap:14px}.control-card{min-height:150px}.control-head{display:flex;align-items:center;justify-content:space-between;margin-bottom:14px}.control-head b{font-size:14px}.control-head span{font-size:11px;color:var(--muted)}.levels{display:grid;grid-template-columns:repeat(5,1fr);gap:7px}.levels.fan{grid-template-columns:repeat(8,1fr)}.tile{height:39px;border:1px solid var(--line);border-radius:12px;background:#ffffff06;color:var(--muted);font-weight:700;cursor:pointer}.tile.active{color:#26170f;background:var(--accent);border-color:var(--accent);box-shadow:0 5px 16px #f1844c25}.actions{display:grid;grid-template-columns:1fr 1fr;gap:10px}.action{padding:12px;border-radius:13px;border:1px solid var(--line);background:#ffffff08;color:var(--text);font-weight:700;cursor:pointer}.action.start{background:#1b9b7130;border-color:#47d7a150;color:#83ecc5}.action.stop{background:#a5374930;border-color:#ff667750;color:#ff9ca7}.action:disabled,.circle:disabled,.tile:disabled{opacity:.42;cursor:not-allowed}.facts{display:grid;grid-template-columns:repeat(4,1fr);gap:10px;margin-top:23px}.fact{padding:13px 15px;border:1px solid var(--line);border-radius:15px;background:#ffffff06}.fact span{display:block;color:var(--muted);font-size:11px}.fact b{display:block;margin-top:4px;font-size:14px;overflow-wrap:anywhere}.temps{display:flex;gap:8px;flex-wrap:wrap;margin-top:13px}.temp{padding:8px 11px;background:#ffffff08;border:1px solid var(--line);border-radius:11px;color:var(--muted);font-size:12px}.temp b{color:var(--text);margin-left:5px}.notice{min-height:22px;margin-top:13px;color:var(--muted);font-size:12px}.notice.error{color:#ff9ca7}.foot{display:flex;justify-content:space-between;gap:10px;color:#75869d;font-size:11px;margin:20px 3px 0}.loading{opacity:.65}
@media(max-width:680px){main{padding:18px 13px 32px}.hero,.controls{grid-template-columns:1fr}.thermostat{min-height:245px}.setpoint strong{font-size:68px}.facts{grid-template-columns:1fr 1fr}.card{padding:18px}.top{margin-bottom:15px}.levels.fan{gap:4px}.tile{height:36px}}
</style></head><body><main>
<header class='top'><div class='brand'><div class='logo'>P</div><div><h1>Palazzetti Hydro 16</h1><p>Contrôle local · Fumis</p></div></div><div class='status'><i class='dot' id='dot'></i><span id='comm'>Connexion…</span></div></header>
<section class='hero'><article class='card thermostat'><div class='eyebrow'>Thermostat · consigne</div><div class='setpoint'><strong id='target'>—</strong><span>°C</span></div><div class='caption'>Consigne · sonde T1 <b id='t1' style='color:var(--text);margin-left:7px'>—</b></div><div class='stepper'><button class='circle' id='minus' aria-label='Diminuer'>−</button><button class='circle' id='plus' aria-label='Augmenter'>+</button><span class='step-label'>Pas de 1 °C · plage 30–80 °C</span></div><div class='notice' id='message'></div><div class='notice' id='commandState'></div></article>
<article class='card hero-side'><div class='burn'><div class='flame'>♨</div><div><strong id='state'>—</strong><small id='stateSub'>État contrôleur</small></div></div><div class='mini'><div><span>Puissance</span><b id='power'>—</b></div><div><span>Ventilateur 1</span><b id='rpm'>—</b></div><div><span>Granulés consommés</span><b id='pellets'>— kg</b></div></div><div class='actions'><button class='action start' id='start'>▶ Démarrer</button><button class='action stop' id='stop'>■ Arrêter</button></div></article></section>
<div class='section-title'>Réglages</div><section class='controls'><article class='card control-card'><div class='control-head'><b>Puissance</b><span>niveaux 1–5</span></div><div class='levels' id='powerLevels'></div></article><article class='card control-card' id='roomFanControl' hidden><div class='control-head'><b>Ventilateur pièce</b><span>niveaux 0–7</span></div><div class='levels fan' id='fanLevels'></div></article></section>
<section class='facts'><div class='fact'><span>État brut</span><b id='rawStatus'>—</b></div><div class='fact'><span>Contrôleur</span><b id='identity'>—</b></div><div class='fact'><span>Profil UI</span><b id='ui'>—</b></div><div class='fact'><span>Communication</span><b id='age'>—</b></div></section><div class='temps' id='temps'></div><footer class='foot'><span>Commandes protégées par les contrôles de capacité et de fraîcheur ESPHome.</span><span>Actualisation 5 s</span></footer>
<script>
const q=id=>document.getElementById(id), powerBox=q('powerLevels'), fanBox=q('fanLevels');
for(let i=1;i<=5;i++){let b=document.createElement('button');b.className='tile';b.textContent=i;b.onclick=()=>send('power',i);powerBox.appendChild(b)}
for(let i=0;i<=7;i++){let b=document.createElement('button');b.className='tile';b.textContent=i;b.onclick=()=>send('room_fan',i);fanBox.appendChild(b)}
let cache=null;
async function refresh(){try{let r=await fetch('/palazzetti/state',{cache:'no-store'});if(!r.ok)throw Error('HTTP '+r.status);let d=await r.json();cache=d;q('roomFanControl').hidden=!d.roomFanEnabled;q('dot').className='dot'+(d.fresh?' online':'');q('comm').textContent=d.fresh?'Connecté · données à jour':(d.connected?'Données périmées':'Hors ligne');q('target').textContent=d.setpoint??'—';q('t1').textContent=d.temperatures&&d.temperatures.length?Number(d.temperatures[0]).toFixed(1)+' °C':'—';q('power').textContent=d.power===null?'—':'Niveau '+d.power;q('rpm').textContent=d.fan1rpm===null?'—':d.fan1rpm+' rpm';q('pellets').textContent=d.pelletKg===null?'— kg':Number(d.pelletKg).toLocaleString('fr-FR')+' kg';q('rawStatus').textContent=d.status??'—';q('identity').textContent=d.model===null?'—':d.model+' / '+d.version+' / '+d.core;q('ui').textContent=d.uiConfig??'—';q('age').textContent=d.fresh?'OK':'À vérifier';q('commandState').textContent=!d.controlsEnabled?'Commandes désactivées dans la configuration':(({queued:'Commande en attente',confirmed:'Commande confirmée',uncertain:'Résultat incertain — vérifier le poêle',rejected:'Commande refusée'})[d.commandResult]||'');let states={'0x0000':'Arrêté','0x0001':'Arrêt chrono','0x0002':'Test feu','0x0003':'Montée en température','0x0004':'Allumage','0x0005':'Test allumage','0x0006':'En fonctionnement','0x0007':'Modulation','0x0008':'Limite fumées','0x0009':'Veille éco','0x000A':'Extinction','0x000B':'Nettoyage','0x000C':'Refroidissement','0x0011':'Maintien du feu','0x00EF':'Alarme porte','0x00F0':'Erreur feu','0x00F1':'Alarme cheminée','0x00F3':'Erreur grille','0x00F4':'Alarme NTC2','0x00F5':'Alarme NTC3','0x00F6':'Alarme TC2','0x00F7':'Alarme porte','0x00F8':'Alarme pression','0x00F9':'Alarme NTC1','0x00FA':'Alarme TC1','0x00FC':'Alarme gaz','0x00FD':'Plus de granulés','0x00FE':'Erreur configuration'};q('state').textContent=states[d.status]||'État contrôleur';q('stateSub').textContent=d.fresh?'Poêle · état confirmé':'État conservé · données périmées';[...powerBox.children].forEach((b,i)=>{b.classList.toggle('active',d.power===i+1);b.disabled=!d.fresh||!d.controlsEnabled||d.power===null});[...fanBox.children].forEach((b,i)=>{b.classList.toggle('active',d.roomFan===i);b.disabled=!d.fresh||!d.controlsEnabled||d.roomFan===null});q('plus').disabled=!d.fresh||!d.controlsEnabled||d.setpoint===null||d.setpoint>=80;q('minus').disabled=!d.fresh||!d.controlsEnabled||d.setpoint===null||d.setpoint<=30;q('start').disabled=!d.fresh||!d.controlsEnabled||d.status===null;q('stop').disabled=!d.fresh||!d.controlsEnabled||d.status===null;q('temps').innerHTML=(d.temperatures||[]).map((v,i)=>'<div class=temp>T'+(i+1)+' <b>'+v.toFixed(1)+' °C</b></div>').join('');}catch(e){q('comm').textContent='Dashboard indisponible';q('dot').className='dot';q('message').textContent='Lecture impossible — réessayer après reconnexion.';q('message').className='notice error'}}
async function send(action,value){if(!cache||!cache.fresh){q('message').textContent='Commande bloquée : données poêle périmées.';q('message').className='notice error';return}let body=new URLSearchParams({action});if(value!==undefined)body.set('value',value);q('message').textContent='Envoi…';q('message').className='notice';try{let r=await fetch('/palazzetti/control?'+body.toString(),{method:'POST'});if(!r.ok)throw Error('HTTP '+r.status);q('message').textContent='Demande mise en file — attente du retour contrôleur…';setTimeout(refresh,1200)}catch(e){q('message').textContent='Commande refusée ou non envoyée.';q('message').className='notice error'}}
q('minus').onclick=()=>{if(cache)send('setpoint',Math.max(30,cache.setpoint-1))};q('plus').onclick=()=>{if(cache)send('setpoint',Math.min(80,cache.setpoint+1))};q('start').onclick=()=>{if(confirm('Démarrer le poêle maintenant ?'))send('start')};q('stop').onclick=()=>{if(confirm('Arrêter le poêle ? Le contrôleur effectuera son cycle normal d’extinction.'))send('stop')};refresh();setInterval(refresh,5000);
</script></main></body></html>)HTML";
#ifdef USE_ESP8266
  request->send_P(200, ESPHOME_F("text/html; charset=utf-8"), PAGE);
#else
  request->send(200, ESPHOME_F("text/html; charset=utf-8"), PAGE);
#endif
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
  stream->print(ESPHOME_F(",\"setpoint\":"));
  if (this->stove_->get_setpoint() != 0)
    stream->print(this->stove_->get_setpoint());
  else
    stream->print(ESPHOME_F("null"));
  stream->print(ESPHOME_F(",\"roomFanEnabled\":"));
  stream->print(this->show_room_fan_ ? ESPHOME_F("true") : ESPHOME_F("false"));
  stream->print(ESPHOME_F(",\"roomFan\":"));
  if (this->show_room_fan_ && this->stove_->get_room_fan() <= 7)
    stream->print(this->stove_->get_room_fan());
  else
    stream->print(ESPHOME_F("null"));
  stream->print(ESPHOME_F(",\"uiConfig\":"));
  if (this->stove_->has_ui_config())
    stream->print(this->stove_->get_ui_config());
  else
    stream->print(ESPHOME_F("null"));
  stream->print(ESPHOME_F(",\"pelletKg\":"));
  if (this->stove_->has_pellet_quantity_used())
    stream->print(this->stove_->get_pellet_quantity_used());
  else
    stream->print(ESPHOME_F("null"));
  stream->print(ESPHOME_F(",\"controlsEnabled\":"));
  stream->print(this->stove_->is_control_enabled() ? ESPHOME_F("true") : ESPHOME_F("false"));
  stream->print(ESPHOME_F(",\"commandResult\":\""));
  stream->print(this->stove_->get_last_command_result());
  stream->print(ESPHOME_F("\""));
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
