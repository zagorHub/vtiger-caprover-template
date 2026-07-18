# Dispositivo 2 — Interfaccia diretta CN105 (ESP32)

Si collega al connettore di servizio **CN105** sulla scheda dell'unità interna
del MSZ-GA25VA e parla il protocollo seriale Mitsubishi. Controlla **e legge**
lo stato reale: acceso/spento, modalità, set-point, **temperatura ambiente** e
stato operativo.

> ⚠️ Prima leggi **[../../docs/SICUREZZA.md](../../docs/SICUREZZA.md)**.
> Si lavora dentro l'unità: togli sempre l'alimentazione 230 V dal
> sezionatore/interruttore dedicato prima di aprire.

## Distinta componenti (BOM)

| # | Componente | Valore / Modello | Q.tà | Note |
|---|---|---|---|---|
| 1 | Scheda ESP32 | ESP32-WROOM-32 DevKitC | 1 | |
| 2 | Connettore | JST **PAP-05V-S** (femmina, passo 2,0 mm) + housing | 1 | mate del CN105 |
| 3 | Cavetti | 5 fili Dupont / AWG26 | 1 set | |
| 4 | Level shifter | modulo bidirezionale a MOSFET (BSS138), 4 canali | 1 | 5 V ↔ 3,3 V |
| 5 | Convertitore DC-DC | buck 12 V → 5 V (MP1584 / Mini-360) | 1 | alimenta l'ESP32 dal CN105 |
| 6 | Condensatore | 470–1000 µF / 16 V elettrolitico | 1 | stabilizza il 5 V nei picchi WiFi |
| 7 | Scatolina | contenitore stampato 3D / ABS | 1 | opzionale |

Costo indicativo: **15–20 €**.

> In alternativa al connettore JST puoi usare un **cavo CN105 già pronto**
> (venduto per progetti "Mitsubishi WiFi / HeatPump"): ha il connettore corretto
> e 5 fili volanti.

## Pinout del connettore CN105

Guardando il connettore sulla scheda (5 pin in fila):

| Pin | Segnale | Collegamento lato ESP32 |
|-----|---------|-------------------------|
| 1 | **12 V** | ingresso del buck DC-DC (→ 5 V → VIN ESP32) |
| 2 | **GND** | GND comune (ESP32 + buck + level shifter) |
| 3 | 5 V | alimenta il lato **HV** del level shifter (rif. 5 V) |
| 4 | **TX** (unità → controller, 5 V) | → HV1 del level shifter → LV1 → **GPIO16 (RX2)** |
| 5 | **RX** (controller → unità, 5 V) | ← HV2 del level shifter ← LV2 ← **GPIO17 (TX2)** |

> La numerazione è stampata sulla scheda o deducibile: il pin 1 è di solito
> quello con il 12 V. **Verifica con un multimetro** (12 V tra pin1 e pin2)
> prima di collegare qualsiasi cosa.

## Schema di collegamento

![Schema Dispositivo 2 CN105](schematic.svg)

Versione ASCII equivalente:

```
 CN105 (scheda unità interna)                 ESP32 (3,3 V logic)
 ┌───────────────────────┐
 │ pin1  12V ─────────────┐
 │ pin2  GND ───────────┐ │
 │ pin3  5V ──────────┐ │ │
 │ pin4  TX (5V) ───┐ │ │ │
 │ pin5  RX (5V) ─┐ │ │ │ │
 └────────────────│─│─│─│─│──────────────────────────────
                  │ │ │ │ └──► [BUCK 12V→5V] ──► 5V/VIN ESP32
                  │ │ │ └────────────────────────► GND (comune)
                  │ │ └──► HVcc (5V) del level shifter
                  │ │
     LEVEL SHIFTER (BSS138, bidirezionale)
     HV side (5V)              LV side (3,3V, = 3V3 ESP32)
     ┌─────────────┐          ┌─────────────┐
     │ HV1 ◄── pin4├──────────┤ LV1 ──► GPIO16 (RX2)
     │ HV2 ──► pin5├──────────┤ LV2 ◄── GPIO17 (TX2)
     │ HVcc = pin3 │          │ LVcc = 3V3 ESP32
     │ GND  = GND  │          │ GND  = GND
     └─────────────┘          └─────────────┘
```

Regole d'oro:
- **GND unico** condiviso tra CN105, buck, level shifter ed ESP32.
- **LVcc** del level shifter va al **3V3** dell'ESP32; **HVcc** al **5 V** del
  CN105 (pin 3).
- **Incrocio TX/RX**: il TX dell'unità (pin4) entra nel RX dell'ESP32 (GPIO16),
  il TX dell'ESP32 (GPIO17) va al RX dell'unità (pin5).

> Pin UART configurabili in `firmware/cn105-direct/include/config.h`
> (`CN105_RX_PIN`, `CN105_TX_PIN`).

## Alimentazione

Puoi alimentare tutto dal CN105 (pin1 12 V → buck → 5 V), così il dispositivo
si accende insieme all'unità e non serve un alimentatore esterno. Regola il buck
a **5,0 V** prima di collegarlo all'ESP32 e aggiungi il condensatore da 470–1000 µF
sul 5 V per assorbire i picchi di corrente del WiFi (evita reset casuali).

## Caricamento firmware

```bash
cd firmware/cn105-direct
cp include/config.example.h include/config.h   # compila WiFi/MQTT
pio run -t upload
pio device monitor      # deve stampare  [HP] connect() = OK
```

Se vedi `connect() = FALLITO`: TX/RX invertiti, manca il GND comune, level
shifter non alimentato, o baud/formato errati (deve essere 2400 8E1, gestito dal
firmware).

## Cosa leggi

Sull'interfaccia web (`http://mitsubishi-cn105.local`) e su MQTT/Home Assistant:

- **Acceso/Spento reale** (`power`)
- Modalità attiva, set-point, velocità ventola, deflettori
- **Temperatura ambiente** misurata dall'unità (`room_temp`)
- **Operativo** (`operating`) e frequenza compressore: distingue "acceso ma in
  attesa" da "sta effettivamente raffreddando/scaldando".
