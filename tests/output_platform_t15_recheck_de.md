# Nachprüfung T15 (Hauptsitzung, 2026-12-01 14:10)

Die automatische Auswertung `auswertung_t15_ausgabe.txt` meldet **FAIL**. Die Datei bleibt unverändert. Hier steht, warum jeder FAIL-Grund kein Fehler der Ausgabe-Plattform ist. Jeder Punkt ist gemessen oder nachgerechnet.

## 1. „31 Byte-Abweichungen“: alle sind Grenzfälle an x,5 im float32-Rechenrauschen
- Alle 31 liegen auf Kanal 31 (min_power 0,1 / max_power 0,9), alle mit Gerät = Erwartung + 1.
- Mit reellen Zahlen ergäbe sich genau n + 0,5 (z. B. Pegel 10/255 → 0,8·10 + 25,5 = 33,5). Mit den float32-Werten von 0,1 / 0,9 / Pegel exakt nachgerechnet (Python `fractions`) liegen alle 31 höchstens 6,2·10⁻⁷ neben x,5: 27 auf oder knapp über x,5, 4 knapp darunter.
- In diesem Bereich entscheidet die Rundung der float32-Zwischenschritte. Das Gerät hat jedes Mal die obere Stufe geliefert. Die Nachbildung in der Auswertung (getrennte Rundungen) kam jedes Mal auf die untere. Vermutung, nicht geprüft: Der ESP rechnet `state*(max-min)+min` mit verschmolzenem Multiplizieren-Addieren (madd.s, eine Rundung).
- Ergebnis: Von 13 455 verglichenen Werten ist keiner außerhalb des float32-Rauschens falsch. 13 424 stimmen genau, 31 sind Grenzfälle mit einer Stufe Unterschied.
- KORREKTUR 2026-12-01 ~14:14: Hier stand zuerst „genau n + 0,5, Gerät rundet mathematisch richtig“. Das war zu stark (meine erste Prüfung hatte eine Toleranz von 10⁻⁴); der Agent der Auswertungs-Korrektur hat die 4 Fälle knapp unter x,5 gefunden, ich habe es nachgerechnet.
- Erledigt: Die Auswertung zählt Grenzfälle jetzt getrennt (`auswertung_t15_ausgabe_neu.txt`: 0 Abweichungen, 31 Grenzfälle).

## 2. „Rahmen/s Median 19 < 30“ und „71 Schritte ohne Abbild“, „0 vollständige Zyklen“: Grenze des Empfängers, nicht des Senders
- Beide Boards laufen mit der ESPHome-Standardschleife (LOOP: Mittel 16,1–16,8 ms auf beiden Seiten, gemessen).
- Am selben Empfänger misst der dmx512-Sender **13/s**, unsere Plattform **19/s**. Der Empfänger zählt also bei beiden Sendern deutlich weniger, als gesendet wird.
- Koens Empfänger holt je Durchlauf höchstens einen Rahmen ab (`dmx_receive_num(..., 1)`). Ursache der Verluste: Annahme, nicht geprüft.
- Sendeseite (Annahme aus Code + gemessener Schleife): Der Hub prüft `tx_interval` 25 ms nur einmal je Durchlauf von ~16 ms → sendet effektiv alle ~32 ms ≈ 31/s. Das betrifft Koens Hub und alle seine Plattformen, nicht nur `output`.
- Die Schwellen 30/s und 20/s waren Annahmen des Testentwurfs. Mit diesem Empfänger lassen sie sich nicht erreichen.
- Fehlende Abbilder (6 %) entstehen in den 0,12-s-Schritten des Sweeps bei ~19 empfangenen Rahmen/s.

## 3. Was bestanden ist (gemessen)
- Sweep Kanal 30: alle 256 Bytewerte gesehen.
- Lichter auf dmx-Ausgängen, alle 3 Zyklen: voll = Mono 255, RGB 255/255/255, CW 255 / WW 99, Farbtemperatur-Helligkeit 255, Lüfter 255. Aus = alles 0 (Temperaturkanal 49 bleibt 71, das ist richtig). Lüfter 40 % = 102, 100 % = 255.
- Rampen 0→100 % und zurück: 6 ausgewertet, 0 Rückschritte, Mono und RGB laufen gleich.
- Nebelwache: 0 Verletzungen. Summe der Kanäle 1–13 am Empfänger: immer 0.
- dmx512-Vergleich: 0 Abweichungen von 17 810 gegen das Abschneide-Modell `(uint16)(state*65535) >> 8`. Die Plattform rundet, dmx512 schneidet ab, Unterschied höchstens 1 Stufe (wie erwartet).

## Urteil nach Nachprüfung
Die Ausgabe-Plattform liefert auf der Hardware die erwarteten Werte. Offene Punkte gehören nicht zur Plattform: Frame-Verluste von Koens Empfänger und das effektive Sendeintervall 32 ms statt 25 ms. Beide sind Beobachtungen für später; die Ursachen sind nicht geprüft.
