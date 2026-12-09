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
main{max-width:980px;margin:auto;padding:28px 20px 44px}.top{display:flex;align-items:center;justify-content:space-between;gap:12px;margin-bottom:22px}.top-actions{display:flex;align-items:center;gap:8px}.lang-toggle{display:flex;align-items:center;gap:6px;border:1px solid var(--line);border-radius:999px;background:#ffffff08;color:var(--text);padding:8px 10px;font:inherit;font-size:12px;cursor:pointer;white-space:nowrap}.flag{display:inline-block;width:18px;height:12px;border-radius:2px;box-shadow:0 0 0 1px #ffffff35;flex:none}.lang-toggle[data-lang='fr'] .flag{background:linear-gradient(90deg,#0055a4 0 33.3%,#fff 33.3% 66.6%,#ef4135 66.6% 100%)}.lang-toggle[data-lang='en'] .flag{background:linear-gradient(27deg,transparent 42%,#fff 42% 48%,#c8102e 48% 53%,#fff 53% 59%,transparent 59%),linear-gradient(-27deg,transparent 42%,#fff 42% 48%,#c8102e 48% 53%,#fff 53% 59%,transparent 59%),linear-gradient(90deg,transparent 35%,#fff 35% 65%,transparent 65%),linear-gradient(0deg,transparent 27%,#fff 27% 73%,transparent 73%),linear-gradient(90deg,transparent 42%,#c8102e 42% 58%,transparent 58%),linear-gradient(0deg,transparent 38%,#c8102e 38% 62%,transparent 62%),#012169}.brand{display:flex;align-items:center;gap:13px}.logo{width:44px;height:44px;border-radius:15px;background:linear-gradient(145deg,#ffb36b,#e36c36);display:grid;place-items:center;color:#29170d;font-size:23px;font-weight:800;box-shadow:0 8px 24px #f1844c38}.brand h1{font-size:19px;letter-spacing:.01em;margin:0}.brand p{margin:2px 0 0;color:var(--muted);font-size:12px}.status{border:1px solid var(--line);border-radius:999px;padding:8px 12px;color:var(--muted);font-size:12px;display:flex;align-items:center;gap:8px;background:#ffffff08}.dot{width:8px;height:8px;border-radius:50%;background:var(--red)}.dot.online{background:var(--green);box-shadow:0 0 12px #47d7a177}
.hero{display:grid;grid-template-columns:1.15fr .85fr;gap:14px}.card{background:linear-gradient(145deg,#192538,#121b2a);border:1px solid var(--line);border-radius:22px;padding:22px;box-shadow:0 18px 48px #0002}.thermostat{min-height:278px;position:relative;overflow:hidden}.thermostat:after{content:'';position:absolute;width:220px;height:220px;border-radius:50%;right:-75px;top:-95px;background:#ff98500d;pointer-events:none}.eyebrow{font-size:11px;letter-spacing:.13em;color:var(--muted);font-weight:700;text-transform:uppercase}.setpoint{display:flex;align-items:flex-start;gap:6px;margin:12px 0 0}.setpoint strong{font-size:76px;line-height:1;font-weight:650;letter-spacing:-.06em}.setpoint span{font-size:23px;color:var(--muted);padding-top:7px}.caption{color:var(--muted);font-size:13px}.stepper{display:flex;align-items:center;gap:10px;margin-top:22px}.circle{width:42px;height:42px;border-radius:14px;border:1px solid var(--line);background:#ffffff0b;color:var(--text);font-size:23px;cursor:pointer}.circle:hover,.tile:hover{border-color:#ff9b5588;background:#ff9b5514}.step-label{font-size:12px;color:var(--muted);padding-left:4px}.hero-side{display:flex;flex-direction:column;justify-content:space-between;gap:14px}.burn{display:flex;align-items:center;gap:13px}.flame{width:48px;height:48px;border-radius:16px;background:#ff9b5518;color:var(--accent);display:grid;place-items:center;font-size:24px}.burn strong{display:block;font-size:18px}.burn small{color:var(--muted)}.mini{display:grid;grid-template-columns:1fr 1fr;gap:10px}.mini>div{padding:13px;background:#ffffff07;border:1px solid var(--line);border-radius:15px}.mini span{display:block;color:var(--muted);font-size:11px}.mini b{font-size:18px;display:block;margin-top:4px}.section-title{font-size:13px;font-weight:700;margin:23px 2px 10px;color:#d9e3ef}.controls{display:grid;grid-template-columns:repeat(auto-fit,minmax(300px,1fr));gap:14px}.control-card{min-height:150px}.control-head{display:flex;align-items:center;justify-content:space-between;margin-bottom:14px}.control-head b{font-size:14px}.control-head span{font-size:11px;color:var(--muted)}.levels{display:grid;grid-template-columns:repeat(5,1fr);gap:7px}.levels.fan{grid-template-columns:repeat(8,1fr)}.tile{height:39px;border:1px solid var(--line);border-radius:12px;background:#ffffff06;color:var(--muted);font-weight:700;cursor:pointer}.tile.active{color:#26170f;background:var(--accent);border-color:var(--accent);box-shadow:0 5px 16px #f1844c25}.actions{display:grid;grid-template-columns:1fr 1fr;gap:10px}.action{padding:12px;border-radius:13px;border:1px solid var(--line);background:#ffffff08;color:var(--text);font-weight:700;cursor:pointer}.action.start{background:#1b9b7130;border-color:#47d7a150;color:#83ecc5}.action.stop{background:#a5374930;border-color:#ff667750;color:#ff9ca7}.action:disabled,.circle:disabled,.tile:disabled{opacity:.42;cursor:not-allowed}.notice{min-height:22px;margin-top:13px;color:var(--muted);font-size:12px}.notice.error{color:#ff9ca7}.loading{opacity:.65}
@media(max-width:680px){main{padding:18px 13px 32px}.top{flex-wrap:wrap}.top-actions{margin-left:auto}.hero,.controls{grid-template-columns:1fr}.thermostat{min-height:245px}.setpoint strong{font-size:68px}.card{padding:18px}.top{margin-bottom:15px}.levels.fan{gap:4px}.tile{height:36px}}
</style></head><body><main>
<header class='top'><div class='brand'><div class='logo'>P</div><div><h1>Palazzetti Hydro 16</h1><p data-i18n='subtitle'>Contrôle local · Fumis</p></div></div><div class='top-actions'><button class='lang-toggle' id='langToggle' type='button' data-lang='fr' title='Changer de langue'><span class='flag' aria-hidden='true'></span><span id='languageCode'>FR</span></button><div class='status'><i class='dot' id='dot'></i><span id='comm'>Connexion…</span></div></div></header>
<section class='hero'><article class='card thermostat'><div class='eyebrow' data-i18n='thermostat'>Thermostat · consigne</div><div class='setpoint'><strong id='target'>—</strong><span>°C</span></div><div class='caption'><span data-i18n='t1Label'>Consigne · sonde T1</span> <b id='t1' style='color:var(--text);margin-left:7px'>—</b></div><div class='stepper'><button class='circle' id='minus' aria-label='Diminuer'>−</button><button class='circle' id='plus' aria-label='Augmenter'>+</button><span class='step-label' data-i18n='step'>Pas de 1 °C · plage 30–80 °C</span></div><div class='notice' id='message'></div><div class='notice' id='commandState'></div></article>
<article class='card hero-side'><div class='burn'><div class='flame'>♨</div><div><strong id='state'>—</strong><small id='stateSub'>Poêle · état confirmé</small></div></div><div class='mini'><div><span data-i18n='power'>Puissance</span><b id='power'>—</b></div><div><span data-i18n='fan1'>Ventilateur 1</span><b id='rpm'>—</b></div><div><span data-i18n='pellets'>Granulés consommés</span><b id='pellets'>— kg</b></div></div><div class='actions'><button class='action start' id='start'><span>▶</span> <span data-i18n='start'>Démarrer</span></button><button class='action stop' id='stop'><span>■</span> <span data-i18n='stop'>Arrêter</span></button></div></article></section>
<div class='section-title' data-i18n='settings'>Réglages</div><section class='controls'><article class='card control-card'><div class='control-head'><b data-i18n='power'>Puissance</b><span data-i18n='powerLevels'>niveaux 1–5</span></div><div class='levels' id='powerLevels'></div></article><article class='card control-card' id='roomFanControl' hidden><div class='control-head'><b data-i18n='roomFan'>Ventilateur pièce</b><span data-i18n='roomFanLevels'>niveaux 0–7</span></div><div class='levels fan' id='fanLevels'></div></article></section>
<script>
const q=id=>document.getElementById(id), powerBox=q('powerLevels'), fanBox=q('fanLevels');
const TEXT={
fr:{subtitle:'Contrôle local · Fumis',connecting:'Connexion…',connected:'Connecté · données à jour',stale:'Données périmées',offline:'Hors ligne',thermostat:'Thermostat · consigne',t1Label:'Consigne · sonde T1',step:'Pas de 1 °C · plage 30–80 °C',power:'Puissance',fan1:'Ventilateur 1',pellets:'Granulés consommés',start:'Démarrer',stop:'Arrêter',settings:'Réglages',powerLevels:'niveaux 1–5',roomFan:'Ventilateur pièce',roomFanLevels:'niveaux 0–7',decrease:'Diminuer',increase:'Augmenter',stateConfirmed:'Poêle · état confirmé',stateStale:'État conservé · données périmées',controlsDisabled:'Commandes désactivées dans la configuration',queued:'Commande en attente',confirmed:'Commande confirmée',uncertain:'Résultat incertain — vérifier le poêle',rejected:'Commande refusée',controllerState:'État contrôleur',level:'Niveau',staleCommand:'Commande bloquée : données poêle périmées.',sending:'Envoi…',queuedResponse:'Demande mise en file — attente du retour contrôleur…',commandFailed:'Commande refusée ou non envoyée.',startConfirm:'Démarrer le poêle maintenant ?',stopConfirm:'Arrêter le poêle ? Le contrôleur effectuera son cycle normal d’extinction.',dashboardError:'Dashboard indisponible',readFailed:'Lecture impossible — réessayer après reconnexion.',changeLanguage:'Changer de langue'},
en:{subtitle:'Local control · Fumis',connecting:'Connecting…',connected:'Connected · data fresh',stale:'Data is stale',offline:'Offline',thermostat:'Thermostat · setpoint',t1Label:'Setpoint · probe T1',step:'1 °C steps · range 30–80 °C',power:'Power',fan1:'Fan 1',pellets:'Pellets used',start:'Start',stop:'Stop',settings:'Controls',powerLevels:'levels 1–5',roomFan:'Room fan',roomFanLevels:'levels 0–7',decrease:'Decrease',increase:'Increase',stateConfirmed:'Stove · state confirmed',stateStale:'Last state · data stale',controlsDisabled:'Controls disabled in configuration',queued:'Command queued',confirmed:'Command confirmed',uncertain:'Delivery uncertain — check stove',rejected:'Command rejected',controllerState:'Controller state',level:'Level',staleCommand:'Command blocked: stove data is stale.',sending:'Sending…',queuedResponse:'Request queued — waiting for controller read-back…',commandFailed:'Command rejected or not sent.',startConfirm:'Start the stove now?',stopConfirm:'Stop the stove? The controller will run its normal shutdown cycle.',dashboardError:'Dashboard unavailable',readFailed:'Unable to read — retry after reconnecting.',changeLanguage:'Change language'}
};
const STATE_TEXT={
fr:{'0x0000':'Arrêté','0x0001':'Arrêt chrono','0x0002':'Test feu','0x0003':'Montée en température','0x0004':'Allumage','0x0005':'Test allumage','0x0006':'En fonctionnement','0x0007':'Modulation','0x0008':'Limite fumées','0x0009':'Veille éco','0x000A':'Extinction','0x000B':'Nettoyage','0x000C':'Refroidissement','0x0011':'Maintien du feu','0x00EF':'Alarme porte','0x00F0':'Erreur feu','0x00F1':'Alarme cheminée','0x00F3':'Erreur grille','0x00F4':'Alarme NTC2','0x00F5':'Alarme NTC3','0x00F6':'Alarme TC2','0x00F7':'Alarme porte','0x00F8':'Alarme pression','0x00F9':'Alarme NTC1','0x00FA':'Alarme TC1','0x00FC':'Alarme gaz','0x00FD':'Plus de granulés','0x00FE':'Erreur configuration'},
en:{'0x0000':'Stopped','0x0001':'Chrono stop','0x0002':'Fire test','0x0003':'Heating up','0x0004':'Ignition','0x0005':'Ignition test','0x0006':'Operating','0x0007':'Modulating','0x0008':'Flue temperature limit','0x0009':'Eco standby','0x000A':'Shutdown','0x000B':'Cleaning','0x000C':'Cooling','0x0011':'Fire maintenance','0x00EF':'Door alarm','0x00F0':'Fire error','0x00F1':'Chimney alarm','0x00F3':'Grate error','0x00F4':'NTC2 alarm','0x00F5':'NTC3 alarm','0x00F6':'TC2 alarm','0x00F7':'Door alarm','0x00F8':'Pressure alarm','0x00F9':'NTC1 alarm','0x00FA':'TC1 alarm','0x00FC':'Gas alarm','0x00FD':'Out of pellets','0x00FE':'Configuration error'}
};
let storedLanguage=null;try{storedLanguage=localStorage.getItem('palazzetti_dashboard_language')}catch(e){}
let language=storedLanguage==='en'?'en':'fr',languageChosen=storedLanguage==='en'||storedLanguage==='fr',cache=null;
const t=key=>TEXT[language][key]||key;
function applyLanguage(){document.documentElement.lang=language;document.querySelectorAll('[data-i18n]').forEach(el=>{el.textContent=t(el.dataset.i18n)});q('langToggle').dataset.lang=language;q('languageCode').textContent=language.toUpperCase();q('langToggle').title=t('changeLanguage');q('minus').setAttribute('aria-label',t('decrease'));q('plus').setAttribute('aria-label',t('increase'));if(cache)renderState(cache);else q('comm').textContent=t('connecting')}
function setLanguage(next,persist=true){language=next;languageChosen=true;if(persist){try{localStorage.setItem('palazzetti_dashboard_language',language)}catch(e){}}applyLanguage();q('message').textContent='';q('message').className='notice'}
function renderState(d){q('roomFanControl').hidden=!d.roomFanEnabled;q('dot').className='dot'+(d.fresh?' online':'');q('comm').textContent=d.fresh?t('connected'):(d.connected?t('stale'):t('offline'));q('target').textContent=d.setpoint??'—';q('t1').textContent=d.temperatures&&d.temperatures.length?Number(d.temperatures[0]).toFixed(1)+' °C':'—';q('power').textContent=d.power===null?'—':t('level')+' '+d.power;q('rpm').textContent=d.fan1rpm===null?'—':d.fan1rpm+' rpm';q('pellets').textContent=d.pelletKg===null?'— kg':Number(d.pelletKg).toLocaleString(language==='fr'?'fr-FR':'en-GB')+' kg';q('commandState').textContent=!d.controlsEnabled?t('controlsDisabled'):({queued:t('queued'),confirmed:t('confirmed'),uncertain:t('uncertain'),rejected:t('rejected')}[d.commandResult]||'');q('state').textContent=STATE_TEXT[language][d.status]||t('controllerState');q('stateSub').textContent=d.fresh?t('stateConfirmed'):t('stateStale');[...powerBox.children].forEach((b,i)=>{b.classList.toggle('active',d.power===i+1);b.disabled=!d.fresh||!d.controlsEnabled||d.power===null});[...fanBox.children].forEach((b,i)=>{b.classList.toggle('active',d.roomFan===i);b.disabled=!d.fresh||!d.controlsEnabled||d.roomFan===null});q('plus').disabled=!d.fresh||!d.controlsEnabled||d.setpoint===null||d.setpoint>=80;q('minus').disabled=!d.fresh||!d.controlsEnabled||d.setpoint===null||d.setpoint<=30;q('start').disabled=!d.fresh||!d.controlsEnabled||d.status===null;q('stop').disabled=!d.fresh||!d.controlsEnabled||d.status===null}
q('langToggle').onclick=()=>setLanguage(language==='fr'?'en':'fr');
applyLanguage();
for(let i=1;i<=5;i++){let b=document.createElement('button');b.className='tile';b.textContent=i;b.onclick=()=>send('power',i);powerBox.appendChild(b)}
for(let i=0;i<=7;i++){let b=document.createElement('button');b.className='tile';b.textContent=i;b.onclick=()=>send('room_fan',i);fanBox.appendChild(b)}
async function refresh(){
  try {
    const response = await fetch('/palazzetti/state', {cache: 'no-store'});
    if (!response.ok) throw Error('HTTP ' + response.status);
    const data = await response.json();
    if (!languageChosen) {
      language = data.defaultLanguage === 'en' ? 'en' : 'fr';
      languageChosen = true;
      applyLanguage();
    }
    cache = data;
    renderState(data);
  } catch (error) {
    q('comm').textContent = t('dashboardError');
    q('dot').className = 'dot';
    q('message').textContent = t('readFailed');
  }
}
async function send(action,value){if(!cache||!cache.fresh){q('message').textContent=t('staleCommand');q('message').className='notice error';return}let body=new URLSearchParams({action});if(value!==undefined)body.set('value',value);q('message').textContent=t('sending');q('message').className='notice';try{let r=await fetch('/palazzetti/control?'+body.toString(),{method:'POST'});if(!r.ok)throw Error('HTTP '+r.status);q('message').textContent=t('queuedResponse');setTimeout(refresh,1200)}catch(e){q('message').textContent=t('commandFailed');q('message').className='notice error'}}
q('minus').onclick=()=>{if(cache)send('setpoint',Math.max(30,cache.setpoint-1))};q('plus').onclick=()=>{if(cache)send('setpoint',Math.min(80,cache.setpoint+1))};q('start').onclick=()=>{if(confirm(t('startConfirm')))send('start')};q('stop').onclick=()=>{if(confirm(t('stopConfirm')))send('stop')};refresh();setInterval(refresh,5000);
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
  stream->print(ESPHOME_F(",\"defaultLanguage\":\""));
  stream->print(this->french_ ? ESPHOME_F("fr") : ESPHOME_F("en"));
  stream->print(ESPHOME_F("\""));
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
