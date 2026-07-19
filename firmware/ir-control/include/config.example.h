// Copia questo file in "config.h" e inserisci i tuoi dati.
// config.h NON viene versionato (vedi .gitignore).
#pragma once

// ---- WiFi ----
#define WIFI_SSID       "TUA_RETE_WIFI"
#define WIFI_PASSWORD   "TUA_PASSWORD"
#define HOSTNAME        "mitsubishi-ir"

// ---- MQTT (opzionale, per Home Assistant) ----
// Lascia MQTT_HOST vuoto ("") per disabilitare MQTT e usare solo l'interfaccia web.
#define MQTT_HOST       "192.168.1.10"
#define MQTT_PORT       1883
#define MQTT_USER       ""
#define MQTT_PASSWORD   ""
#define MQTT_BASE_TOPIC "casa/clima/soggiorno"   // topic base per comandi/stato

// ---- Hardware ----
// GPIO a cui è collegato il LED IR (tramite transistor). Vedi hardware/device1-ir.
#define IR_LED_PIN      4
// GPIO del LED di stato integrato (facoltativo). -1 per disabilitare.
#define STATUS_LED_PIN  2
