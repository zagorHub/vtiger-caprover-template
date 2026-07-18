# Sicurezza

Leggere **prima** di realizzare o installare i dispositivi.

## Rete 230 V (solo Dispositivo 2 — CN105)

- L'unità interna è alimentata a **230 V**. Prima di aprire il frontale
  **togli l'alimentazione** dal sezionatore/interruttore magnetotermico
  dedicato e verifica l'assenza di tensione.
- Il connettore CN105 è a bassissima tensione (5–12 V), ma per raggiungerlo
  apri una zona che contiene anche circuiti a 230 V: **non lavorare mai sotto
  tensione**.
- Se non hai dimestichezza con impianti elettrici, fatti assistere da un
  tecnico. Il Dispositivo 1 (IR) non richiede di aprire nulla ed è privo di
  questo rischio.

## Scariche elettrostatiche (ESD)

- La scheda dell'unità è sensibile all'ESD. Scaricati toccando una massa metallica
  prima di manipolare i connettori; evita ambienti molto secchi/moquette.

## Garanzia

- Collegarsi al CN105 è reversibile e non modifica la scheda, ma un intervento
  interno **può incidere sulla garanzia** del produttore/installatore.
  Valuta il rischio; se l'unità è in garanzia, il Dispositivo 1 (IR) è la scelta
  più prudente.

## Alimentazione dal CN105

- Il pin 12 V del CN105 ha corrente limitata. Usa un buck efficiente e il
  condensatore di filtro indicato per evitare cali di tensione quando il WiFi
  trasmette. Non prelevare più di ~300–500 mA.
- Regola e **verifica il buck a 5,0 V con il multimetro prima** di collegarlo
  all'ESP32.

## Livelli logici

- Il CN105 lavora a **5 V**; i GPIO dell'ESP32 **non sono 5 V tolerant**.
  Usa sempre il level shifter: collegare direttamente 5 V a un GPIO può
  danneggiare l'ESP32.

## Interferenze e collocazione

- Isola i cavi volanti e fissa il modulo così che non tocchi parti in
  movimento (ventola) o lo scambiatore. Tieni i cavi lontani dalla zona 230 V.

## Uso responsabile

- Automazioni che accendono/spengono il clima da remoto: prevedi limiti di
  temperatura e orari sensati per non sprecare energia o creare condizioni
  scomode/insicure per chi è in casa.
