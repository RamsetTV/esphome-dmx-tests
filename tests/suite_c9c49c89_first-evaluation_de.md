# Pruefbericht Kopf c9c49c89

Erzeugt 2026-12-01 14:56 | Logs: `logs/`
Kopf-Angaben: esp_dmx bec2584e4b17770d48a11e7fca9d17d3baa90424, RDM-Option False

| Stufe | Erwartung | Gemessen | Urteil |
|---|---|---|---|
| t1 | Abstand der Hauptprogramm-Durchlaeufe im Fade < 5 ms ueber ruhig; keine "wait_sent false"; >= 20 Rahmen/s | Unterschied 0.29 ms (groesster 38.3 ms), wait_false 0, Rahmen/s ruhig 30.9 / Fade 30.5 | BESTANDEN |
| t2 | tx_interval 1 s: im Fade <= 1,6 x ruhig und ruhig 0,8 bis 1,25 Rahmen/s | Rahmen/s ruhig 0.99, im Fade 0.79 | BESTANDEN |
| t9 | >= 20 Rahmen/s kommen an (Hub sendet selbst) | 30.8 Rahmen/s (2218 Rahmen) | BESTANDEN |
| t8 | Pause: Sensoren K30/K31 = -1 nach 4,5 bis 8 s, Warnung "DMX input timeout", nach der Pause <= 3 s wieder 77 | Timeout-Wert -1 nach 5.3 s, Pausenende K30 -1 / K31 -1, Warnzeilen 2, wieder 77 nach 0.3 s | BESTANDEN |
| t8_aus | Pause: K30 bleibt 77 (kein -1, keine Warnung); nach der Pause <= 3 s weiter 77 | Timeout-Wert None, Pausenende K30 77, Warnzeilen 0, wieder 77 nach 0.4 s | BESTANDEN |
| k12 | Kanal nie empfangen -> NaN (feste Sensoren K30/K60 und Dyn); Kanal im kurzen Rahmen (24, 20) -> Wert; Kanal 60 nie empfangen -> NaN | 3 von 5 Pruefungen bestanden, 1 nicht, 1 ohne Daten (Abweichung bei: MARKE a0 frischer Empfaenger, nur kurze Rahmen) | NICHT BESTANDEN |
| t10 | Werte 0..255 kommen an; 256 und -1 werden verworfen (alter Wert bleibt); 12,5 -> 12; Kanalwahl 0, 513, 1,5 -> NaN; 31 -> 0; 30 -> 77 | 17 von 18 Pruefungen bestanden, 0 nicht, 1 ohne Daten | UNVOLLSTAENDIG |
| k11 | K30/K60 und Dyn auf Kanal 30/60 (nicht im Rahmen, schon empfangen) behalten den letzten Wert; Kanal 24 -> 222, 20 -> 111 | 3 von 5 Pruefungen bestanden, 1 nicht, 1 ohne Daten (Abweichung bei: MARKE e0 kurze Rahmen nach vollen) | NICHT BESTANDEN |
| t13a | Empfaenger auf UART2 sieht N30/N60 vom UART1-Sender | 1 von 2 Pruefungen bestanden, 0 nicht, 1 ohne Daten | UNVOLLSTAENDIG |
| t13b | Sender auf UART2 erreicht Empfaenger auf UART1 | 3 von 4 Pruefungen bestanden, 0 nicht, 1 ohne Daten | UNVOLLSTAENDIG |
| Sicherheit | Nebelwache | Kanal 1-13 blieben in allen Stufen 0 | 0 Verletzungen in 10 Sender-Protokollen | BESTANDEN |
| Sicherheit | Rueckweg | Nebel-Controller wiederhergestellt, Stand gleich dem gesicherten | ende ausgefuehrt: True, Abweichungen: 0, Fehler: keine | BESTANDEN |
| Pruefen | Konfig-Matrix | alle 21 Faelle wie erwartet | 21 von 21 wie erwartet | BESTANDEN |
| Pruefen | Compile-Matrix | alle 6 Faelle wie erwartet | 6 von 6 wie erwartet | BESTANDEN |
| Bauen | alle Pruef-Firmware baut | 9 ERFOLG, 0 FEHLER | BESTANDEN |

Summe: 10 bestanden, 2 nicht bestanden, 3 unvollstaendig, 0 ohne Daten. "Unvollstaendig" und "ohne Daten" gelten als NICHT geprueft.

## Einzelpruefungen der Schrittstufen

| Stufe - Schritt | Erwartung | Gemessen | Urteil |
|---|---|---|---|
| k12 - MARKE a0 frischer Empfaenger, nur kurze Rahmen | dyn=nan, k30=nan, k60=nan | dyn=-9 k30=nan k60=nan -> dyn=-9 statt nan | NICHT BESTANDEN |
| k12 - p2: Kanal = 24 | dyn=222, k30=nan, k60=nan | dyn=222 k30=nan k60=nan | BESTANDEN |
| k12 - p2: Kanal = 20 | dyn=111 | dyn=111 k30=nan k60=nan | BESTANDEN |
| k12 - p2: Kanal = 60 | dyn=nan | dyn=nan k30=nan k60=nan | BESTANDEN |
| k12 - p2: Kanal = 24 | dyn=222 | keine Messzeile im Fenster | KEINE DATEN |
| t10 - MARKE b0 volle Rahmen | dyn=0, k30=0, k60=0 | dyn=0 k30=0 k60=0 | BESTANDEN |
| t10 - p2: Kanal = 30 | dyn=0 | dyn=0 k30=0 k60=0 | BESTANDEN |
| t10 - p1: N30 = 77 | dyn=77, k30=77 | dyn=77 k30=77 k60=0 | BESTANDEN |
| t10 - p1: N60 = 120 | dyn=77, k30=77, k60=120 | dyn=77 k30=77 k60=120 | BESTANDEN |
| t10 - p1: N30 = 255 | dyn=255, k30=255 | dyn=255 k30=255 k60=120 | BESTANDEN |
| t10 - p1: N30 = 0 | dyn=0, k30=0 | dyn=0 k30=0 k60=120 | BESTANDEN |
| t10 - p1: N30 = 256 | dyn=0, k30=0 | dyn=0 k30=0 k60=120 | BESTANDEN |
| t10 - p1: N30 = -1 | dyn=0, k30=0 | dyn=0 k30=0 k60=120 | BESTANDEN |
| t10 - p1: N30 = 12.5 | dyn=12, k30=12 | dyn=12 k30=12 k60=120 | BESTANDEN |
| t10 - p1: N30 = 77 | dyn=77, k30=77 | dyn=77 k30=77 k60=120 | BESTANDEN |
| t10 - p2: Kanal = 60 | dyn=120 | dyn=120 k30=77 k60=120 | BESTANDEN |
| t10 - p2: Kanal = 0 | dyn=nan | dyn=nan k30=77 k60=120 | BESTANDEN |
| t10 - p2: Kanal = 60 | dyn=120 | dyn=120 k30=77 k60=120 | BESTANDEN |
| t10 - p2: Kanal = 513 | dyn=nan | dyn=nan k30=77 k60=120 | BESTANDEN |
| t10 - p2: Kanal = 60 | dyn=120 | dyn=120 k30=77 k60=120 | BESTANDEN |
| t10 - p2: Kanal = 1.5 | dyn=nan | dyn=nan k30=77 k60=120 | BESTANDEN |
| t10 - p2: Kanal = 31 | dyn=0 | dyn=0 k30=77 k60=120 | BESTANDEN |
| t10 - p2: Kanal = 30 | dyn=77, k30=77, k60=120 | keine Messzeile im Fenster | KEINE DATEN |
| k11 - MARKE e0 kurze Rahmen nach vollen | dyn=77, k30=77, k60=120 | dyn=222 k30=77 k60=120 -> dyn=222 statt 77 | NICHT BESTANDEN |
| k11 - p2: Kanal = 24 | dyn=222, k30=77, k60=120 | dyn=222 k30=77 k60=120 | BESTANDEN |
| k11 - p2: Kanal = 20 | dyn=111 | dyn=111 k30=77 k60=120 | BESTANDEN |
| k11 - p2: Kanal = 60 | dyn=120 | dyn=120 k30=77 k60=120 | BESTANDEN |
| k11 - p2: Kanal = 30 | dyn=77, k30=77, k60=120 | keine Messzeile im Fenster | KEINE DATEN |
| t13a - p1: N60 = 120 | dyn=77, k30=77, k60=120 | dyn=77 k30=77 k60=120 | BESTANDEN |
| t13a - p1: N30 = 33 | dyn=33, k30=33, k60=120 | keine Messzeile im Fenster | KEINE DATEN |
| t13b - MARKE d0 Sender UART2 | k30=0, k60=0 | dyn=0 k30=0 k60=0 | BESTANDEN |
| t13b - p1: N30 = 55 | dyn=55, k30=55 | dyn=55 k30=55 k60=0 | BESTANDEN |
| t13b - p1: N60 = 66 | dyn=55, k30=55, k60=66 | dyn=55 k30=55 k60=66 | BESTANDEN |
| t13b - p1: N30 = 222 | dyn=222, k30=222, k60=66 | keine Messzeile im Fenster | KEINE DATEN |

Kein vorheriger Bericht in `berichte\` - kein Vergleich.
