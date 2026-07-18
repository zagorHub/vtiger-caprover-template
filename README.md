# Controllo Climatizzatore Mitsubishi MSZ-GA25VA con ESP32

Due dispositivi elettronici basati su **ESP32** per comandare e monitorare un
climatizzatore split **Mitsubishi Electric MSZ-GA25VA** (unità interna della
serie MSZ-GA, 2,5 kW).

| | **Dispositivo 1 — IR** | **Dispositivo 2 — CN105 (diretto)** |
|---|---|---|
| Principio | Emula il telecomando via **infrarossi** | Si collega al connettore di servizio **CN105** sulla scheda |
| Collegamento | Nessun cavo, punta l'unità | Cablaggio diretto sulla scheda interna |
| Controllo | On/off, modalità, temperatura, ventola, deflettore | Idem |
| **Lettura stato reale** | ❌ No (comunicazione a senso unico) | ✅ **Sì**: acceso/spento, modalità, set-point, **temperatura ambiente**, stato operativo |
| Installazione | Immediata, non invasiva | Richiede aprire il frontale (5 min) |
| Rischio garanzia | Nullo | Basso (connettore di servizio, reversibile) |
| Costo | ~8-12 € | ~15-20 € |

> **In breve:** il Dispositivo 1 è la soluzione più semplice e non invasiva ma
> non può sapere se il climatizzatore è realmente acceso. Il Dispositivo 2 è
> quello che chiedi quando vuoi **anche leggere se è acceso o spento**: si
> interfaccia direttamente con la scheda tramite il protocollo seriale
> Mitsubishi sul connettore CN105.

---

## Struttura del repository

```
firmware/
  ir-control/        Firmware Dispositivo 1 (IR)  — PlatformIO / Arduino
  cn105-direct/      Firmware Dispositivo 2 (CN105) — PlatformIO / Arduino
esphome/
  mitsubishi-ir.yaml        Alternativa "no-code" per il Dispositivo 1
  mitsubishi-cn105.yaml     Alternativa "no-code" per il Dispositivo 2
hardware/
  device1-ir/        Schema, BOM e cablaggio del Dispositivo 1
  device2-cn105/     Schema, BOM e cablaggio del Dispositivo 2
docs/
  SICUREZZA.md       Note di sicurezza (230 V, garanzia, ESD)
  PROTOCOLLO.md      Dettagli del connettore CN105 e del protocollo seriale
```

## Da dove iniziare

1. Leggi **[docs/SICUREZZA.md](docs/SICUREZZA.md)** prima di toccare qualsiasi cosa.
2. Scegli il dispositivo:
   - Vuoi qualcosa di rapido e non invasivo → **[hardware/device1-ir](hardware/device1-ir/README.md)**
   - Vuoi leggere lo stato acceso/spento → **[hardware/device2-cn105](hardware/device2-cn105/README.md)**
3. Scegli il firmware:
   - **Facile / consigliato:** ESPHome (file YAML in `esphome/`) — integrazione
     immediata con Home Assistant, aggiornamenti OTA.
   - **Controllo totale:** progetti PlatformIO in `firmware/` (C++/Arduino, con
     interfaccia web + MQTT autonomi, non richiedono Home Assistant).

## Compatibilità

- Unità: **Mitsubishi Electric MSZ-GA25VA** (serie MSZ-GA). Lo stesso progetto
  funziona su gran parte delle serie MSZ (GA/GE/DM/FH/AP...) perché condividono
  il protocollo IR Mitsubishi a 144 bit e il connettore di servizio CN105.
- MCU: ESP32 (DevKitC, WROOM-32, ESP32-C3, ecc.). Il codice IR gira anche su
  ESP8266 cambiando i pin.

## Licenza

MIT — vedi `LICENSE`.
