# Dispositivo 1 — Emettitore IR (ESP32)

Emula il telecomando del Mitsubishi MSZ-GA25VA con un LED a infrarossi.
Non invasivo, non tocca la scheda del climatizzatore. **Non** legge lo stato.

## Distinta componenti (BOM)

| # | Componente | Valore / Modello | Q.tà | Note |
|---|---|---|---|---|
| 1 | Scheda ESP32 | ESP32-WROOM-32 DevKitC (o ESP32-C3 Super Mini) | 1 | WiFi integrato |
| 2 | LED infrarosso | 940 nm, 5 mm (es. TSAL6200 / TSAL6400) | 1 | 940 nm, NON 850 nm |
| 3 | Transistor NPN | 2N2222 / BC337 / S8050 | 1 | driver del LED |
| 4 | Resistenza base | 1 kΩ (1/4 W) | 1 | GPIO → base |
| 5 | Resistenza LED | 33–47 Ω (1/2 W) | 1 | limita la corrente del LED |
| 6 | Alimentatore | USB 5 V / 1 A | 1 | per l'ESP32 |
| 7 | Basetta / PCB | breadboard o millefori | 1 | |

Costo indicativo: **8–12 €**.

> **Perché il transistor?** Un GPIO dell'ESP32 eroga ~12 mA max; un LED IR per
> avere buona portata vuole 100–200 mA impulsivi. Il transistor fa da
> interruttore pilotato dal GPIO e lascia passare la corrente dal 3V3/5V.

## Schema di collegamento

![Schema Dispositivo 1 IR](schematic.svg)

Versione ASCII equivalente:

```
                        +5V (VIN/5V della ESP32)
                          │
                        [ R2 ]  33–47 Ω
                          │
                     ┌────┴────┐
                     │  LED IR │  (940 nm)  anodo in alto
                     │   ▼▼▼   │
                     └────┬────┘  catodo
                          │
                          C  (collettore)
   GPIO4 ──[ R1 1kΩ ]── B  ( 2N2222 )
                          E  (emettitore)
                          │
                         GND ──────── GND della ESP32
```

Collegamenti in tabella:

| ESP32 | verso |
|---|---|
| GPIO4 | R1 (1 kΩ) → base del transistor |
| 5V / VIN | R2 (33–47 Ω) → anodo LED IR |
| GND | emettitore transistor + GND comune |

Il catodo del LED va al collettore; l'emettitore a GND. Così quando GPIO4 va
alto il transistor conduce e il LED lampeggia con la portante a 38 kHz gestita
dal firmware.

> Pin configurabile in `firmware/ir-control/include/config.h` (`IR_LED_PIN`).
> Su ESP8266 usa `D2`/GPIO4 allo stesso modo.

## Montaggio e posizionamento

- Punta il LED verso l'unità interna, entro ~5 m e in linea d'aria con il
  ricevitore del split (in basso a destra, dietro il flap).
- Per portata maggiore puoi mettere 2 LED IR in serie (aumenta R2 di
  conseguenza) oppure usare un secondo transistor.

## Caricamento firmware

```bash
cd firmware/ir-control
cp include/config.example.h include/config.h   # e compila i tuoi dati
pio run -t upload
pio device monitor
```

Poi apri `http://mitsubishi-ir.local` (o l'IP mostrato sul monitor seriale).

## Verifica rapida

- Il telefono con fotocamera "vede" la luce IR: inquadra il LED mentre invii un
  comando, dovresti vedere un bagliore violaceo lampeggiare.
- Se il clima non risponde: controlla 940 nm (non 850), la polarità del LED e la
  distanza.
