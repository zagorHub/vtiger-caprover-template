# Protocolli — IR e CN105

## Dispositivo 1 — Protocollo IR Mitsubishi

La serie MSZ-GA usa il protocollo IR "Mitsubishi AC" a **144 bit** (18 byte),
gestito dalla classe `IRMitsubishiAC` della libreria **IRremoteESP8266**.

- Portante: **38 kHz**.
- Il frame contiene power, modalità, temperatura (16–31 °C), velocità ventola,
  posizione deflettore e un checksum. La libreria costruisce e calcola tutto:
  imposti i campi con `setPower/setMode/setTemp/setFan/setVane` e chiami `send()`.
- **Limite intrinseco:** è una trasmissione unidirezionale. Il telecomando (e
  quindi questo dispositivo) invia lo stato completo "assoluto" ogni volta, ma
  non riceve nulla dall'unità. Perciò non è possibile sapere via IR se il
  climatizzatore è davvero acceso o a quale temperatura si trovi la stanza.

Se il tuo esemplare non rispondesse al profilo standard, si possono catturare i
codici reali del telecomando con un ricevitore IR (TSOP38238) e la funzione di
dump di IRremoteESP8266, poi rigiocarli grezzi (`sendRaw`).

## Dispositivo 2 — Protocollo seriale CN105

Il connettore di servizio **CN105** (presente su gran parte delle unità
Mitsubishi Electric) espone una UART TTL con questi parametri:

- **2400 baud, 8 bit, parità pari, 1 stop (8E1)**
- Livelli logici **5 V**
- Frame proprietario Mitsubishi con header `0xFC`, tipo pacchetto, lunghezza,
  payload e checksum.

La libreria **SwiCago/HeatPump** implementa questo protocollo:

- **Scrittura:** power, mode (HEAT/COOL/DRY/FAN/AUTO), set-point, ventola,
  deflettori verticale/orizzontale.
- **Lettura (ciò che rende possibile sapere se è acceso):**
  - `getPowerSettingBool()` → **acceso/spento**
  - `getSettings()` → modalità, set-point, ventola, deflettori correnti
  - `getRoomTemperature()` → **temperatura ambiente** misurata dall'unità
  - `getStatus()` → `operating` (sta effettivamente lavorando) e
    `compressorFrequency`
- **Event-driven:** `setSettingsChangedCallback` / `setStatusChangedCallback`
  vengono richiamate quando l'unità cambia stato (anche se qualcuno usa il
  telecomando fisico), così lo stato resta sempre sincronizzato.

### Pinout CN105 (riassunto)

| Pin | Segnale | Tensione |
|-----|---------|----------|
| 1 | 12 V | alimentazione |
| 2 | GND | — |
| 3 | 5 V | riferimento logico |
| 4 | TX (unità→controller) | 5 V |
| 5 | RX (controller→unità) | 5 V |

> Dettagli di cablaggio e level shifting in
> [../hardware/device2-cn105/README.md](../hardware/device2-cn105/README.md).

## Perché due dispositivi

| Requisito | IR | CN105 |
|---|:--:|:--:|
| Inviare comandi | ✅ | ✅ |
| **Sapere se è acceso/spento** | ❌ | ✅ |
| Leggere la temperatura ambiente | ❌ | ✅ |
| Rilevare comandi dati dal telecomando fisico | ❌ | ✅ |
| Installazione non invasiva | ✅ | ❌ |

Il Dispositivo 2 è quello che risponde alla parte "…e legge anche se è acceso o
spento" della richiesta.
