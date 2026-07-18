/*
 * Dispositivo 1 — Controllo IR del climatizzatore Mitsubishi MSZ-GA25VA
 * ---------------------------------------------------------------------
 * ESP32 + LED infrarosso a 940 nm (pilotato da un transistor).
 * Emula il telecomando: on/off, modalita', temperatura, ventola, deflettore.
 *
 * ATTENZIONE: la comunicazione IR e' a senso unico. Questo dispositivo
 * NON puo' sapere se il climatizzatore e' realmente acceso o spento: mantiene
 * solo lo stato "che pensa" di aver inviato. Se serve leggere lo stato reale,
 * usa il Dispositivo 2 (CN105).
 *
 * Interfacce disponibili:
 *   - Pagina web sull'IP del dispositivo (comando manuale + API REST)
 *   - MQTT con auto-discovery Home Assistant (se MQTT_HOST e' configurato)
 *
 * Librerie: IRremoteESP8266, PubSubClient, ArduinoJson.
 */

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <IRremoteESP8266.h>
#include <IRsend.h>
#include <ir_Mitsubishi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

#include "config.h"

// --------------------------------------------------------------------------
// Stato del climatizzatore (quello che crediamo di aver impostato)
// --------------------------------------------------------------------------
IRMitsubishiAC ac(IR_LED_PIN);

struct AcState {
  bool     power = false;
  uint8_t  mode  = kMitsubishiAcCool;   // Cool/Heat/Dry/Fan/Auto
  uint8_t  temp  = 24;                  // 16..31 gradi C
  uint8_t  fan   = kMitsubishiAcFanAuto;
  uint8_t  vane  = kMitsubishiAcVaneAuto;
} state;

WebServer   server(80);
WiFiClient  espClient;
PubSubClient mqtt(espClient);

// --------------------------------------------------------------------------
// Utility di mappatura testo <-> costanti libreria
// --------------------------------------------------------------------------
const char* modeToStr(uint8_t m) {
  switch (m) {
    case kMitsubishiAcCool: return "cool";
    case kMitsubishiAcHeat: return "heat";
    case kMitsubishiAcDry:  return "dry";
    case kMitsubishiAcFan:  return "fan_only";
    case kMitsubishiAcAuto: return "auto";
    default:                return "cool";
  }
}

bool strToMode(const String& s, uint8_t& out) {
  if (s == "cool")      out = kMitsubishiAcCool;
  else if (s == "heat") out = kMitsubishiAcHeat;
  else if (s == "dry")  out = kMitsubishiAcDry;
  else if (s == "fan_only" || s == "fan") out = kMitsubishiAcFan;
  else if (s == "auto") out = kMitsubishiAcAuto;
  else return false;
  return true;
}

// --------------------------------------------------------------------------
// Invio del comando IR: costruisce il frame e lo trasmette
// --------------------------------------------------------------------------
void sendIR() {
  ac.setPower(state.power);
  ac.setMode(state.mode);
  ac.setTemp(state.temp);
  ac.setFan(state.fan);
  ac.setVane(state.vane);
  ac.send();

  if (STATUS_LED_PIN >= 0) {
    digitalWrite(STATUS_LED_PIN, HIGH);
    delay(30);
    digitalWrite(STATUS_LED_PIN, LOW);
  }
  Serial.printf("[IR] inviato: power=%d mode=%s temp=%u\n",
                state.power, modeToStr(state.mode), state.temp);
}

// --------------------------------------------------------------------------
// MQTT — pubblicazione stato + auto-discovery Home Assistant
// --------------------------------------------------------------------------
bool mqttEnabled() { return strlen(MQTT_HOST) > 0; }

String topicState()   { return String(MQTT_BASE_TOPIC) + "/state"; }
String topicCmdMode() { return String(MQTT_BASE_TOPIC) + "/mode/set"; }
String topicCmdTemp() { return String(MQTT_BASE_TOPIC) + "/temp/set"; }
String topicCmdFan()  { return String(MQTT_BASE_TOPIC) + "/fan/set"; }

void publishState() {
  if (!mqttEnabled() || !mqtt.connected()) return;
  JsonDocument doc;
  doc["power"] = state.power ? "ON" : "OFF";
  doc["mode"]  = state.power ? modeToStr(state.mode) : "off";
  doc["temp"]  = state.temp;
  doc["fan"]   = (state.fan == kMitsubishiAcFanAuto) ? "auto" : String(state.fan);
  char buf[192];
  serializeJson(doc, buf, sizeof(buf));
  mqtt.publish(topicState().c_str(), buf, true);
}

void publishDiscovery() {
  if (!mqttEnabled()) return;
  // Config MQTT Climate per Home Assistant
  JsonDocument doc;
  doc["name"]                 = "Climatizzatore Mitsubishi (IR)";
  doc["unique_id"]            = String(HOSTNAME) + "_climate";
  doc["modes"][0] = "off"; doc["modes"][1] = "cool"; doc["modes"][2] = "heat";
  doc["modes"][3] = "dry"; doc["modes"][4] = "fan_only"; doc["modes"][5] = "auto";
  doc["min_temp"]             = 16;
  doc["max_temp"]             = 31;
  doc["temp_step"]            = 1;
  doc["mode_command_topic"]   = topicCmdMode();
  doc["temperature_command_topic"] = topicCmdTemp();
  doc["fan_mode_command_topic"]    = topicCmdFan();
  doc["mode_state_topic"]     = topicState();
  doc["mode_state_template"]  = "{{ value_json.mode }}";
  doc["temperature_state_topic"]    = topicState();
  doc["temperature_state_template"] = "{{ value_json.temp }}";

  JsonObject dev = doc["device"].to<JsonObject>();
  dev["identifiers"][0] = HOSTNAME;
  dev["name"] = "Mitsubishi MSZ-GA25VA (IR)";
  dev["model"] = "MSZ-GA25VA";
  dev["manufacturer"] = "Mitsubishi Electric";

  char buf[1024];
  serializeJson(doc, buf, sizeof(buf));
  String cfgTopic = "homeassistant/climate/" + String(HOSTNAME) + "/config";
  mqtt.publish(cfgTopic.c_str(), buf, true);
}

void onMqtt(char* topic, byte* payload, unsigned int len) {
  String t(topic);
  String msg; msg.reserve(len);
  for (unsigned int i = 0; i < len; i++) msg += (char)payload[i];

  if (t == topicCmdMode()) {
    if (msg == "off") { state.power = false; }
    else { uint8_t m; if (strToMode(msg, m)) { state.mode = m; state.power = true; } }
  } else if (t == topicCmdTemp()) {
    state.temp = constrain(msg.toInt(), 16, 31);
  } else if (t == topicCmdFan()) {
    state.fan = (msg == "auto") ? kMitsubishiAcFanAuto : constrain(msg.toInt(), 1, 4);
  } else {
    return;
  }
  sendIR();
  publishState();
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
// Interfaccia web
// --------------------------------------------------------------------------
const char PAGE[] PROGMEM = R"HTML(
<!doctype html><html lang="it"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Mitsubishi MSZ-GA25VA</title>
<style>
 body{font-family:system-ui,sans-serif;max-width:420px;margin:24px auto;padding:0 16px}
 h1{font-size:1.2rem} .row{display:flex;gap:8px;margin:10px 0;align-items:center}
 button,select,input{font-size:1rem;padding:10px;border-radius:8px;border:1px solid #ccc}
 button{cursor:pointer;flex:1} .on{background:#2e7d32;color:#fff} .off{background:#c62828;color:#fff}
 #t{font-size:2rem;text-align:center}
</style></head><body>
<h1>Mitsubishi MSZ-GA25VA &mdash; Controllo IR</h1>
<div class="row">
  <button class="on"  onclick="cmd('power=on')">Accendi</button>
  <button class="off" onclick="cmd('power=off')">Spegni</button>
</div>
<div id="t">-- &deg;C</div>
<div class="row">
  <button onclick="cmd('temp=down')">&minus;</button>
  <button onclick="cmd('temp=up')">+</button>
</div>
<div class="row">
  <select id="mode" onchange="cmd('mode='+this.value)">
    <option value="cool">Raffreddamento</option>
    <option value="heat">Riscaldamento</option>
    <option value="dry">Deumidificazione</option>
    <option value="fan_only">Ventilazione</option>
    <option value="auto">Automatico</option>
  </select>
  <select id="fan" onchange="cmd('fan='+this.value)">
    <option value="auto">Ventola Auto</option>
    <option value="1">Ventola 1</option>
    <option value="2">Ventola 2</option>
    <option value="3">Ventola 3</option>
    <option value="4">Ventola 4</option>
  </select>
</div>
<p style="color:#888;font-size:.85rem">Nota: stato locale (IR e' a senso unico).</p>
<script>
 async function refresh(){let r=await fetch('/api/state');let s=await r.json();
   document.getElementById('t').textContent=s.temp+' °C';
   document.getElementById('mode').value=s.mode;
   document.getElementById('fan').value=s.fan;}
 async function cmd(q){await fetch('/api/cmd?'+q);refresh();}
 refresh();
</script></body></html>
)HTML";

void handleRoot() { server.send_P(200, "text/html", PAGE); }

void handleState() {
  JsonDocument doc;
  doc["power"] = state.power;
  doc["mode"]  = state.power ? modeToStr(state.mode) : "off";
  doc["temp"]  = state.temp;
  doc["fan"]   = (state.fan == kMitsubishiAcFanAuto) ? "auto" : String(state.fan);
  String out; serializeJson(doc, out);
  server.send(200, "application/json", out);
}

void handleCmd() {
  bool changed = false;
  if (server.hasArg("power")) {
    state.power = (server.arg("power") == "on"); changed = true;
  }
  if (server.hasArg("temp")) {
    String v = server.arg("temp");
    if (v == "up")        state.temp = min<uint8_t>(state.temp + 1, 31);
    else if (v == "down") state.temp = max<uint8_t>(state.temp - 1, 16);
    else                  state.temp = constrain(v.toInt(), 16, 31);
    changed = true;
  }
  if (server.hasArg("mode")) {
    uint8_t m; if (strToMode(server.arg("mode"), m)) { state.mode = m; state.power = true; changed = true; }
  }
  if (server.hasArg("fan")) {
    String v = server.arg("fan");
    state.fan = (v == "auto") ? kMitsubishiAcFanAuto : constrain(v.toInt(), 1, 4);
    changed = true;
  }
  if (changed) { sendIR(); publishState(); }
  server.send(200, "application/json", "{\"ok\":true}");
}

// --------------------------------------------------------------------------
void setup() {
  Serial.begin(115200);
  if (STATUS_LED_PIN >= 0) pinMode(STATUS_LED_PIN, OUTPUT);
  ac.begin();

  WiFi.mode(WIFI_STA);
  WiFi.setHostname(HOSTNAME);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("[WiFi] connessione");
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 20000) {
    delay(300); Serial.print('.');
  }
  Serial.printf("\n[WiFi] IP: %s\n", WiFi.localIP().toString().c_str());

  if (MDNS.begin(HOSTNAME)) Serial.printf("[mDNS] http://%s.local\n", HOSTNAME);

  if (mqttEnabled()) {
    mqtt.setServer(MQTT_HOST, MQTT_PORT);
    mqtt.setBufferSize(1024);
    mqtt.setCallback(onMqtt);
  }

  server.on("/", handleRoot);
  server.on("/api/state", handleState);
  server.on("/api/cmd", handleCmd);
  server.begin();
  Serial.println("[HTTP] server avviato");
}

void loop() {
  server.handleClient();
  if (mqttEnabled()) {
    if (!mqtt.connected()) {
      static uint32_t last = 0;
      if (millis() - last > 5000) { last = millis(); mqttConnect(); }
    } else {
      mqtt.loop();
    }
  }
}
