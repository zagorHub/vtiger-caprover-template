/*
 * Dispositivo 2 — Interfaccia diretta CN105 del Mitsubishi MSZ-GA25VA
 * ------------------------------------------------------------------
 * L'ESP32 si collega al connettore di servizio CN105 sulla scheda
 * dell'unita' interna e parla il protocollo seriale Mitsubishi
 * (2400 baud, 8E1) tramite la libreria SwiCago/HeatPump.
 *
 * A DIFFERENZA del Dispositivo IR, questo LEGGE lo stato reale:
 *   - acceso / spento  (getPowerSettingBool)
 *   - modalita', set-point, ventola, deflettore
 *   - TEMPERATURA AMBIENTE misurata dall'unita'
 *   - stato operativo (il compressore/valvola sta scaldando/raffreddando)
 *
 * Attenzione hardware: il CN105 lavora a 5 V. Serve un level shifter
 * 5V<->3.3V sui pin TX/RX (vedi hardware/device2-cn105). Alimentare l'ESP32
 * dal pin 12V del CN105 tramite un converter buck a 5V.
 *
 * Librerie: SwiCago/HeatPump, PubSubClient, ArduinoJson.
 */

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <HeatPump.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

#include "config.h"

HeatPump      hp;
WebServer     server(80);
WiFiClient    espClient;
PubSubClient  mqtt(espClient);

bool     unitConnected = false;
uint32_t lastPublish   = 0;

bool mqttEnabled() { return strlen(MQTT_HOST) > 0; }
String topicState()   { return String(MQTT_BASE_TOPIC) + "/state"; }
String topicCmdMode() { return String(MQTT_BASE_TOPIC) + "/mode/set"; }
String topicCmdTemp() { return String(MQTT_BASE_TOPIC) + "/temp/set"; }
String topicCmdFan()  { return String(MQTT_BASE_TOPIC) + "/fan/set"; }

// --------------------------------------------------------------------------
// Costruzione dello stato letto dall'unita' in un JSON
// --------------------------------------------------------------------------
void buildStateJson(JsonDocument& doc) {
  heatpumpSettings s = hp.getSettings();
  doc["connected"]  = unitConnected;
  doc["power"]      = hp.getPowerSettingBool() ? "ON" : "OFF";   // <-- acceso/spento reale
  doc["mode"]       = hp.getPowerSettingBool() ? String(s.mode) : "off"; // HEAT/COOL/DRY/FAN/AUTO
  doc["target_temp"]= hp.getTemperature();          // set-point richiesto
  doc["room_temp"]  = hp.getRoomTemperature();      // temperatura ambiente misurata
  doc["fan"]        = s.fan;                          // AUTO/QUIET/1..4
  doc["vane"]       = s.vane;                         // deflettore verticale
  doc["wide_vane"]  = s.wideVane;                     // deflettore orizzontale
  heatpumpStatus st = hp.getStatus();
  doc["operating"]  = st.operating;                  // true = sta effettivamente lavorando
  doc["compressor_freq"] = st.compressorFrequency;
}

void publishState(bool retained = true) {
  if (!mqttEnabled() || !mqtt.connected()) return;
  JsonDocument doc; buildStateJson(doc);
  char buf[384];
  serializeJson(doc, buf, sizeof(buf));
  mqtt.publish(topicState().c_str(), buf, retained);
}

// --------------------------------------------------------------------------
// Callback della libreria: chiamate quando l'unita' cambia stato
// --------------------------------------------------------------------------
void onSettingsChanged() {
  Serial.printf("[HP] settings: power=%s room=%.1fC\n",
                hp.getPowerSettingBool() ? "ON" : "OFF",
                hp.getRoomTemperature());
  publishState();
}

void onStatusChanged(heatpumpStatus st) {
  Serial.printf("[HP] status: operating=%d room=%.1fC\n", st.operating, st.roomTemperature);
  publishState();
}

// --------------------------------------------------------------------------
// MQTT — comandi e auto-discovery Home Assistant
// --------------------------------------------------------------------------
void publishDiscovery() {
  if (!mqttEnabled()) return;
  JsonDocument doc;
  doc["name"]      = "Climatizzatore Mitsubishi (CN105)";
  doc["unique_id"] = String(HOSTNAME) + "_climate";
  doc["modes"][0]="off"; doc["modes"][1]="cool"; doc["modes"][2]="heat";
  doc["modes"][3]="dry"; doc["modes"][4]="fan_only"; doc["modes"][5]="auto";
  doc["min_temp"]  = 16; doc["max_temp"] = 31; doc["temp_step"] = 0.5;
  doc["mode_command_topic"]        = topicCmdMode();
  doc["temperature_command_topic"] = topicCmdTemp();
  doc["fan_mode_command_topic"]    = topicCmdFan();
  // Stati LETTI dall'unita' -> Home Assistant mostra lo stato REALE
  doc["mode_state_topic"]    = topicState();
  doc["mode_state_template"] = "{{ 'off' if value_json.power == 'OFF' else value_json.mode | lower }}";
  doc["temperature_state_topic"]    = topicState();
  doc["temperature_state_template"] = "{{ value_json.target_temp }}";
  doc["current_temperature_topic"]    = topicState();
  doc["current_temperature_template"] = "{{ value_json.room_temp }}";  // temperatura ambiente reale
  doc["action_topic"]    = topicState();
  doc["action_template"] = "{{ 'off' if value_json.power=='OFF' else ('idle' if not value_json.operating else value_json.mode|lower) }}";

  JsonObject dev = doc["device"].to<JsonObject>();
  dev["identifiers"][0] = HOSTNAME;
  dev["name"] = "Mitsubishi MSZ-GA25VA (CN105)";
  dev["model"] = "MSZ-GA25VA";
  dev["manufacturer"] = "Mitsubishi Electric";

  char buf[1400];
  serializeJson(doc, buf, sizeof(buf));
  String cfgTopic = "homeassistant/climate/" + String(HOSTNAME) + "/config";
  mqtt.publish(cfgTopic.c_str(), buf, true);
}

void applyMode(const String& msg) {
  if (msg == "off") { hp.setPowerSetting(false); }
  else {
    hp.setPowerSetting(true);
    if (msg == "cool")      hp.setModeSetting("COOL");
    else if (msg == "heat") hp.setModeSetting("HEAT");
    else if (msg == "dry")  hp.setModeSetting("DRY");
    else if (msg == "fan_only" || msg == "fan") hp.setModeSetting("FAN");
    else if (msg == "auto") hp.setModeSetting("AUTO");
  }
  hp.update();
}

void onMqtt(char* topic, byte* payload, unsigned int len) {
  String t(topic), msg; msg.reserve(len);
  for (unsigned int i = 0; i < len; i++) msg += (char)payload[i];

  if (t == topicCmdMode())      applyMode(msg);
  else if (t == topicCmdTemp()) { hp.setTemperature(constrain(msg.toFloat(), 16, 31)); hp.update(); }
  else if (t == topicCmdFan())  {
    String f = msg;
    if (f == "auto") f = "AUTO";
    hp.setFanSpeed(f.c_str()); hp.update();
  }
}

void mqttConnect() {
  if (!mqttEnabled() || mqtt.connected()) return;
  String cid = String(HOSTNAME) + "-" + String((uint32_t)ESP.getEfuseMac(), HEX);
  if (mqtt.connect(cid.c_str(), MQTT_USER, MQTT_PASSWORD)) {
    mqtt.subscribe(topicCmdMode().c_str());
    mqtt.subscribe(topicCmdTemp().c_str());
    mqtt.subscribe(topicCmdFan().c_str());
    publishDiscovery();
    publishState();
    Serial.println("[MQTT] connesso");
  }
}

// --------------------------------------------------------------------------
// Interfaccia web (mostra lo stato REALE letto dall'unita')
// --------------------------------------------------------------------------
const char PAGE[] PROGMEM = R"HTML(
<!doctype html><html lang="it"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Mitsubishi CN105</title>
<style>
 body{font-family:system-ui,sans-serif;max-width:440px;margin:24px auto;padding:0 16px}
 h1{font-size:1.15rem} .card{border:1px solid #ddd;border-radius:12px;padding:16px;margin:12px 0}
 .big{font-size:2rem} .k{color:#777} .row{display:flex;gap:8px;margin:8px 0}
 button,select{font-size:1rem;padding:10px;border-radius:8px;border:1px solid #ccc;flex:1;cursor:pointer}
 .on{background:#2e7d32;color:#fff}.off{background:#c62828;color:#fff}
 .pill{display:inline-block;padding:4px 10px;border-radius:999px;font-size:.85rem;color:#fff}
</style></head><body>
<h1>Mitsubishi MSZ-GA25VA &mdash; CN105 (stato reale)</h1>
<div class="card">
  <div>Stato: <span id="power" class="pill">--</span></div>
  <div class="big"><span id="room">--</span> &deg;C <span class="k">ambiente</span></div>
  <div>Set-point: <b id="target">--</b> &deg;C &nbsp; Modalita': <b id="mode">--</b></div>
  <div class="k">Operativo: <span id="op">--</span> &middot; Ventola: <span id="fan">--</span></div>
</div>
<div class="row">
  <button class="on"  onclick="cmd('mode','cool')">ON (Cool)</button>
  <button class="off" onclick="cmd('mode','off')">OFF</button>
</div>
<div class="row">
  <button onclick="step(-0.5)">&minus;</button>
  <button onclick="step(+0.5)">+</button>
  <select id="msel" onchange="cmd('mode',this.value)">
    <option value="cool">Cool</option><option value="heat">Heat</option>
    <option value="dry">Dry</option><option value="fan_only">Fan</option>
    <option value="auto">Auto</option>
  </select>
</div>
<script>
 let last={};
 async function refresh(){let r=await fetch('/api/state');last=await r.json();
   let p=document.getElementById('power');
   p.textContent=last.power; p.style.background=last.power=='ON'?'#2e7d32':'#c62828';
   document.getElementById('room').textContent=last.room_temp;
   document.getElementById('target').textContent=last.target_temp;
   document.getElementById('mode').textContent=last.mode;
   document.getElementById('op').textContent=last.operating?'si':'no';
   document.getElementById('fan').textContent=last.fan;}
 async function cmd(k,v){await fetch('/api/cmd?'+k+'='+v);setTimeout(refresh,700);}
 function step(d){let t=(parseFloat(last.target_temp)||24)+d;cmd('temp',t.toFixed(1));}
 refresh(); setInterval(refresh,5000);
</script></body></html>
)HTML";

void handleRoot()  { server.send_P(200, "text/html", PAGE); }
void handleState() {
  JsonDocument doc; buildStateJson(doc);
  String out; serializeJson(doc, out);
  server.send(200, "application/json", out);
}
void handleCmd() {
  if (server.hasArg("mode")) applyMode(server.arg("mode"));
  if (server.hasArg("temp")) { hp.setTemperature(constrain(server.arg("temp").toFloat(),16,31)); hp.update(); }
  if (server.hasArg("fan"))  { String f=server.arg("fan"); if(f=="auto")f="AUTO"; hp.setFanSpeed(f.c_str()); hp.update(); }
  server.send(200, "application/json", "{\"ok\":true}");
}

// --------------------------------------------------------------------------
void setup() {
  Serial.begin(115200);

  WiFi.mode(WIFI_STA);
  WiFi.setHostname(HOSTNAME);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("[WiFi] connessione");
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 20000) { delay(300); Serial.print('.'); }
  Serial.printf("\n[WiFi] IP: %s\n", WiFi.localIP().toString().c_str());
  if (MDNS.begin(HOSTNAME)) Serial.printf("[mDNS] http://%s.local\n", HOSTNAME);

  if (mqttEnabled()) {
    mqtt.setServer(MQTT_HOST, MQTT_PORT);
    mqtt.setBufferSize(1500);
    mqtt.setCallback(onMqtt);
  }

  server.on("/", handleRoot);
  server.on("/api/state", handleState);
  server.on("/api/cmd", handleCmd);
  server.begin();

  // Collegamento alla scheda del climatizzatore tramite UART2 su pin custom.
  // Su ESP32 si passano i pin RX/TX direttamente a connect() (la libreria
  // esegue Serial2.begin(2400, SERIAL_8E1, RX, TX) internamente).
  hp.setSettingsChangedCallback(onSettingsChanged);
  hp.setStatusChangedCallback(onStatusChanged);
  unitConnected = hp.connect(&Serial2, 2400, CN105_RX_PIN, CN105_TX_PIN);
  Serial.printf("[HP] connect() = %s\n", unitConnected ? "OK" : "FALLITO (controlla cablaggio CN105)");
}

void loop() {
  server.handleClient();
  hp.sync();   // mantiene lo stato allineato con l'unita' e invia gli update in coda

  if (mqttEnabled()) {
    if (!mqtt.connected()) {
      static uint32_t last = 0;
      if (millis() - last > 5000) { last = millis(); mqttConnect(); }
    } else {
      mqtt.loop();
    }
  }

  // Pubblicazione periodica di sicurezza (oltre ai callback event-driven)
  if (millis() - lastPublish > 30000) { lastPublish = millis(); publishState(); }
}
