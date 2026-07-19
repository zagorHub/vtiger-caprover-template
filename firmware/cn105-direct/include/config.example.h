// Copia questo file in "config.h" e inserisci i tuoi dati.
// config.h NON viene versionato (vedi .gitignore).
#pragma once

// ---- WiFi ----
#define WIFI_SSID       "TUA_RETE_WIFI"
#define WIFI_PASSWORD   "TUA_PASSWORD"
#define HOSTNAME        "mitsubishi-cn105"

// ---- MQTT (consigliato per Home Assistant) ----
// Lascia MQTT_HOST vuoto ("") per usare solo l'interfaccia web.
#define MQTT_HOST       "192.168.1.10"
#define MQTT_PORT       1883
#define MQTT_USER       ""
#define MQTT_PASSWORD   ""
#define MQTT_BASE_TOPIC "casa/clima/soggiorno_cn105"

// ---- UART verso il connettore CN105 ----
// Pin dell'ESP32 collegati (tramite level shifter 5V<->3.3V) al CN105.
//   ESP32 RX  <--  CN105 pin 4 (TX unita', 5V)  -> lato LV del level shifter
//   ESP32 TX  -->  CN105 pin 5 (RX unita', 5V)  -> lato LV del level shifter
#define CN105_RX_PIN    16   // RX2 dell'ESP32
#define CN105_TX_PIN    17   // TX2 dell'ESP32
