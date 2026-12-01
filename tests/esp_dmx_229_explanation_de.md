# esp_dmx#229: Ursache, Korrektur, Sicherheit

## Ursache (im Quelltext gelesen, auf dem Geraet noch nicht nachgewiesen)
Die Bibliothek beschreibt jeden RDM-Parameter mit Formatzeichenketten fuer Anfrage und Antwort. Der Handler fuer GET QUEUED_MESSAGE (`src/rdm/responder/queue_status.c`) liest den einen Datenbyte der Anfrage (Status-Typ) mit `rdm_read_pd(..., definition->get.request.format, ...)`. Bei der Registrierung steht aber `.request.format = NULL`.

In `rdm_read_pd` (`src/rdm/driver.c`) ist ein NULL-Format erlaubt (`rdm_format_is_valid(NULL)` liefert true, weil das fuer "keine Daten" gedacht ist). Hat die Anfrage jedoch ein Datenbyte (PDL = 1), ruft die Funktion `rdm_format_encode` auf. Dort wird als Erstes `*format` gelesen, also die Adresse 0. Das ist ein Speicherzugriff auf NULL, der Chip loest eine Ausnahme aus und startet neu. Der Fehler tritt nur bei Anfragen mit Daten auf; ohne Daten (PDL 0) kehrt `rdm_read_pd` vorher mit NACK "Formatfehler" zurueck.

Das Pult aus dem Bericht (grandMA3) und unser Test senden den Status-Typ als ein Datenbyte, deshalb der Absturz. Die Warteschlange ist standardmaessig aktiv (`queue_size_max = 32`); mit `queue_size_max = 0` wird der Parameter gar nicht registriert, daher der Ausweg.

Offen: Warum am 30.11. 13 von 14 Anfragen zum Neustart fuehrten und nicht alle 14, geht aus dem Quelltext nicht hervor. Vermutung (nicht geprueft): eine Anfrage traf den Responder waehrend des Neustarts nach dem vorigen Absturz und wurde nie verarbeitet.

## Korrektur
1. `queue_status.c`: `.get.request.format = "b$"` (ein Byte, Status-Typ). Das ist dieselbe Schreibweise wie bei den anderen Ein-Byte-Parametern (z. B. Geraete-Reset, Personality, Sensor).
2. `driver.c`, `rdm_read_pd`: Wird ein Zielpuffer uebergeben, aber das Format ist NULL, gibt die Funktion 0 zurueck und meldet einen Fehler. Die Handler antworten dann mit NACK "Formatfehler", statt abzustuerzen. Damit ist die ganze Fehlerklasse (kuenftig falsch registrierter Parameter) abgefangen.

## Warum das sicher ist
- Die Aenderung 1 setzt nur den Wert, den der Handler ohnehin erwartet; "b$" ist gueltig (`rdm_format_is_valid`), der Wert wird in `rdm_definition_set` geprueft.
- Die Aenderung 2 greift nur in einem Fall, der vorher zum Absturz fuehrte. Alle Aufrufe mit gueltigem Format und der Aufruf ohne Zielpuffer (`destination == NULL`, Laengenabfrage) verhalten sich wie zuvor.
- Alle anderen Parameter wurden durchgesehen (Tabelle unten): keiner hat dasselbe Problem.
- Die Firmware ist mit dem geaenderten Quelltext uebersetzt (Nachweis ueber `dependencies.lock` und das Objekt `queue_status.c.obj`). Der Hardwaretest steht noch aus (siehe `ABLAUF_229.md`).

## Nebenbefund (nicht geaendert)
In `rdm_format_encode` steht `if (c >= 'A' && c <= 'Z') c += 'A';`. Gemeint ist vermutlich `c += 'a' - 'A'`. Alle Formate der Bibliothek sind klein geschrieben, daher wirkt sich das heute nicht aus.

## Durchsicht aller Parameter (gelesen, Quelltext)
Geprueft: jede Stelle, an der ein Handler `rdm_read_pd` mit einem Format aus der Registrierung aufruft.

| Datei, Handler | benutztes Format | Registrierung | Ergebnis |
|---|---|---|---|
| queue_status.c, GET QUEUED_MESSAGE | get.request | NULL | FEHLER, behoben |
| device_control.c (SET reset) | set.request | "b$" | ok |
| discovery.c (DISC_UNIQUE_BRANCH) | get.request | "uu$" | ok |
| dmx_setup.c (SET DMX_PERSONALITY) | set.request | "b$" | ok |
| dmx_setup.c (GET DMX_PERSONALITY_DESCRIPTION) | get.request | "b$" | ok |
| product_info.c (SET LANGUAGE) | set.request | "a" | ok |
| rdm_info.c (GET PARAMETER_DESCRIPTION) | get.request | "w$" | ok |
| sensor_parameter.c (SENSOR_DEFINITION, SENSOR_VALUE GET/SET, RECORD_SENSORS) | get/set.request | "b$" | ok |
| uebrige PIDs (Antwortformate, PDL-Pruefung) | nur response.format | durchweg gueltige Zeichenketten | ok |

Nicht geprueft: Verhalten auf dem Geraet, Quellen ausserhalb von `src/`.
