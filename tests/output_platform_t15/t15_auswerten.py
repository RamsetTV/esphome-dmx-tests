"""T15 Auswertung (Ausgabe-Plattform output: dmx und Vergleich mit andyboeh/dmx512). Braucht kein Netz und kein Geraet.

  python t15_auswerten.py <empfaenger_log> <sender_log> [--variante ausgabe|dmx512] [--json <datei>]

Eingabe: die Mitschnitte des Harness (Zeilen "YYYY-MM-DD HH:MM:SS.mmm <Zeile>", Kommentarzeilen mit #).
Sender (T15STEP):  n c s ph m w L=<13 Pegel vor der FloatOutput-Abbildung>.
Empfaenger: T15SNAP (ganzer Rahmen beim Markerwechsel, Kanal 30..51), T15RXC (Aenderungen), T15RX: (Rahmen je s), LOOP:.
Je Schritt wird der erwartete Byte-Wert je Kanal nach ESPHome-FloatOutput-Semantik gerechnet (alles in float32 wie auf dem ESP32):
  state = clamp(level, 0, 1);  wenn state != 0 oder nicht zero_means_zero:  state = state * (max_power - min_power) + min_power;
  wenn inverted: state = 1 - state;  dann write_state(state):
  Plattform dmx:    byte = lroundf(clamp(state) * 255)
  Plattform dmx512: byte = (uint16_t)(state * 0xffff) >> 8   (Abschneiden; Quelle dmx512.cpp DMX512Output::write_state)
Letzte Zeile der Ausgabe:  VERDIKT ...
"""
import json, math, re, statistics, struct, sys
from fractions import Fraction

# ------------------------------------------------------------------ float32
def f32(x):
    return struct.unpack('<f', struct.pack('<f', x))[0]

# Ausgaenge 30..42 (Index 0..12): (min_power, max_power, inverted, zero_means_zero) wie in nt15tx.yaml / nt15tx_dmx512.yaml
PARAM = [(0.0, 1.0, False, False), (0.1, 0.9, False, False), (0.2, 1.0, False, True), (0.0, 0.5, False, False), (0.0, 1.0, True, False),
         (0.0, 1.0, False, False), (0.1, 0.9, True, False), (0.0, 1.0, False, False), (0.05, 0.95, False, True), (0.0, 1.0, False, False),
         (0.0, 1.0, False, False), (0.0, 1.0, False, False), (0.0, 1.0, False, False)]


def floatoutput_state(level, mn, mx, inv, zmz):
    s = f32(level)
    s = 0.0 if s < 0.0 else (1.0 if s > 1.0 else s)          # clamp
    mn, mx = f32(mn), f32(mx)
    if s != 0.0 or not zmz:
        s = f32(f32(s * f32(mx - mn)) + mn)
    if inv:
        s = f32(1.0 - s)
    return s


def byte_plattform(state):
    s = 0.0 if not (state > 0.0) else (1.0 if state > 1.0 else state)      # DMXComponent::set_slot_level (dmx.cpp)
    v = f32(s * 255.0)
    return int(math.floor(v + 0.5))                                         # lroundf (positiv: halb nach oben)


def byte_dmx512(state):
    v = int(f32(state * 65535.0)) if state > 0 else 0                       # uint16_t value = state * 0xffff
    return (v & 0xFFFF) >> 8


def exakt255(level, i):
    """state*255 in exakter Bruchrechnung aus den float32-Werten (gleiche FloatOutput-Kette); None wenn nicht ableitbar."""
    mn, mx, inv, zmz = PARAM[i]
    s = f32(level)
    s = 0.0 if s < 0.0 else (1.0 if s > 1.0 else s)
    s = Fraction(s)
    if s != 0 or not zmz:
        s = s * (Fraction(f32(mx)) - Fraction(f32(mn))) + Fraction(f32(mn))
    if inv:
        s = 1 - s
    s = min(max(s, Fraction(0)), Fraction(1))
    return s * 255


def erwartet(level, i, variante):
    st = floatoutput_state(level, *PARAM[i])
    return byte_dmx512(st) if variante == 'dmx512' else byte_plattform(st)


def erwartet_fan(speed, count=100):
    return byte_plattform(f32(f32(speed) / f32(count)))

# ------------------------------------------------------------------ Einlesen
ZEIT = re.compile(r'^\d{4}-\d\d-\d\d \d\d:\d\d:\d\d\.\d{3} (.*)$')
R_STEP = re.compile(r'T15STEP n=(\d+) c=(\d+) s=(\d+) ph=(\d+) m=(\d+) w=(\S*) L=(\S+)')
R_SNAP = re.compile(r'T15SNAP t=(\d+) m=(-?\d+) p=(\d+) V=([\d,]+)')
R_RXC = re.compile(r'T15RXC t=(\d+)((?: \d+=-?\d+)+)')
R_RX = re.compile(r'T15RX: sek=(\d+) fps=(\d+) maxgap=(\d+) gaps50=(\d+) ph=(-?\d+) m=(-?\d+) nebel=(\d+) rahmen=(\d+)')
R_LOOP = re.compile(r'LOOP: n=(\d+) mittel=([\d.]+) ms max=([\d.]+) ms')


def zeilen(pfad):
    erg = []
    for l in open(pfad, encoding='utf-8', errors='replace'):
        l = l.rstrip('\n')
        if l.startswith('#'):
            continue
        m = ZEIT.match(l)
        erg.append(m.group(1) if m else l)
    return erg


def parse_sender(zl):
    steps, wache_ok, wache_bad, fehler = [], 0, 0, 0
    for l in zl:
        m = R_STEP.search(l)
        if m:
            L = [float(x) for x in m.group(7).split(',')]
            if len(L) == 13:
                steps.append(dict(n=int(m.group(1)), c=int(m.group(2)), s=int(m.group(3)), ph=int(m.group(4)), m=int(m.group(5)), w=m.group(6), L=L))
        if 'NEBELWACHE VERLETZT' in l:
            wache_bad += 1
        elif 'NEBELWACHE: ok' in l:
            wache_ok += 1
        if re.search(r'\[E\]', l):
            fehler += 1
    return steps, wache_ok, wache_bad, fehler


def parse_empf(zl):
    ev = []     # (art, daten) in Dateireihenfolge
    for l in zl:
        m = R_SNAP.search(l)
        if m:
            ev.append(('snap', dict(t=int(m.group(1)), m=int(m.group(2)), p=int(m.group(3)), V=[int(x) for x in m.group(4).split(',')])))
            continue
        m = R_RXC.search(l)
        if m:
            tok = [tuple(int(y) for y in x.split('=')) for x in m.group(2).split()]
            ev.append(('rxc', dict(t=int(m.group(1)), tok=tok)))
            continue
        m = R_RX.search(l)
        if m:
            g = [int(x) for x in m.groups()]
            ev.append(('rx', dict(sek=g[0], fps=g[1], maxgap=g[2], gaps50=g[3], ph=g[4], m=g[5], nebel=g[6], rahmen=g[7])))
            continue
        m = R_LOOP.search(l)
        if m:
            ev.append(('loop', dict(mittel=float(m.group(2)), max=float(m.group(3)))))
    return ev

# ------------------------------------------------------------------ Auswertung
ZYKLUS_LAENGE = {'ausgabe': 301, 'dmx512': 296}


def auswerten(emp_zl, snd_zl, variante='ausgabe'):
    out = []
    A = out.append
    steps, wache_ok, wache_bad, fehler_snd = parse_sender(snd_zl)
    ev = parse_empf(emp_zl)
    snaps = [(i, d) for i, (a, d) in enumerate(ev) if a == 'snap']
    fails, warns = [], []
    erg = dict(variante=variante)
    A('=== T15 Auswertung, Variante %s: %d Sender-Schritte, %d Abbilder (SNAP), %d Ereigniszeilen am Empfaenger ===' % (variante, len(steps), len(snaps), len(ev)))
    if not steps or not snaps:
        fails.append('keine Schritt- oder Abbild-Zeilen im Mitschnitt')

    # ---- Sicherheit
    rx = [d for a, d in ev if a == 'rx']
    nebel_max = max([d['nebel'] for d in rx], default=0)
    if variante == 'ausgabe':
        A('NEBELWACHE (Sender): %d Verletzungen, %d ok-Meldungen' % (wache_bad, wache_ok))
        if wache_bad:
            fails.append('NEBELWACHE verletzt (%d)' % wache_bad)
        if wache_ok == 0:
            warns.append('keine NEBELWACHE-ok-Zeile im Mitschnitt (Sender nicht gesehen?)')
    A('Empfaenger: Summe der Kanaele 1-13 im Empfang, groesster Wert: %d' % nebel_max)
    if nebel_max:
        fails.append('Kanal 1-13 am Empfaenger ungleich 0 (Summe %d)' % nebel_max)
    if fehler_snd:
        warns.append('%d [E]-Zeilen im Sender-Mitschnitt' % fehler_snd)

    # ---- Zuordnung Sender-Schritt <-> Abbild (Marker m + Phase p; nur Reihenfolge, keine Uhr)
    paare, fehlend, vor_erstem = [], 0, 0
    j = 0
    erster = False
    for st in steps:
        gefunden = None
        for k in range(j, min(j + 4, len(snaps)) if erster else len(snaps)):
            d = snaps[k][1]
            if d['m'] == st['m'] and d['p'] == st['ph']:
                gefunden = k
                break
        if gefunden is None:
            if erster:
                fehlend += 1
            else:
                vor_erstem += 1
            continue
        erster = True
        paare.append((st, snaps[gefunden][0], snaps[gefunden][1]))
        j = gefunden + 1
    nichtzugeordnet = len(snaps) - len(paare)
    A('Zuordnung: %d Schritte mit Abbild, %d Schritte ohne Abbild (nach dem ersten Treffer), %d Schritte vor dem ersten Treffer, %d Abbilder ohne Schritt'
      % (len(paare), fehlend, vor_erstem, nichtzugeordnet))
    erg.update(paare=len(paare), fehlend=fehlend)
    if fehlend:
        warns.append('%d Schritte ohne Abbild (Marker nicht gesehen: Rahmenverlust oder Empfaenger zu langsam)' % fehlend)
    if paare and fehlend > max(2, 0.02 * len(paare)):
        fails.append('%d Schritte ohne Abbild (> 2 %%)' % fehlend)

    # ---- vollstaendige Zyklen
    zl = ZYKLUS_LAENGE[variante]
    je_c = {}
    for st, _, _ in paare:
        je_c.setdefault(st['c'], set()).add(st['s'])
    voll = sorted(c for c, s in je_c.items() if len(s) >= zl - 2)
    A('vollstaendig ausgewertete Zyklen (>= %d von %d Schritten): %d %s' % (zl - 2, zl, len(voll), voll))
    erg['zyklen'] = len(voll)
    if len(voll) < 2:
        fails.append('weniger als 2 vollstaendige Zyklen (%d)' % len(voll))

    # ---- erwartete Bytes der 13 Ausgaenge
    abw = []
    grenz = []      # exakte x,5-Faelle (nur Plattform ausgabe)
    n_vergl = 0
    for st, idx, d in paare:
        for i in range(13):
            soll = erwartet(st['L'][i], i, variante)
            ist = d['V'][i]
            n_vergl += 1
            if soll != ist:
                if variante == 'ausgabe' and abs(soll - ist) == 1:
                    ex = exakt255(st['L'][i], i)
                    # x,5-Grenzfall: exakter Wert liegt innerhalb des float32-Rechenrauschens (255 * 2^-22) um x,5.
                    # (Mit den float32-Werten von min/max ist der Wert oft knapp UEBER x,5, nicht exakt x,5; Modell und Geraet trennen sich dort.)
                    if abs(ex % 1 - Fraction(1, 2)) <= Fraction(255, 2 ** 22):
                        grenz.append((st['n'], st['w'], 30 + i, st['L'][i], soll, ist, math.floor(ex + Fraction(1, 2))))
                        continue
                abw.append((st['n'], st['w'], 30 + i, st['L'][i], soll, ist))
    A('--- Ausgaenge Kanal 30..42: %d Werte verglichen (Modell: %s), Abweichungen: %d ---' % (n_vergl, 'lroundf(state*255)' if variante == 'ausgabe' else '(uint16)(state*65535) >> 8', len(abw)))
    for n, w, ch, lv, soll, ist in abw[:15]:
        A('   Schritt %d (%s) Kanal %d: Pegel %.9g erwartet %d erhalten %d' % (n, w, ch, lv, soll, ist))
    if len(abw) > 15:
        A('   ... %d weitere' % (len(abw) - 15))
    if grenz:
        gleich = sum(1 for g in grenz if g[5] == g[6])
        A('Grenzfaelle x,5: %d (Geraet = exakte Rundung half-away-from-zero: %d)' % (len(grenz), gleich))
        for n, w, ch, lv, soll, ist, ex in grenz[:5]:
            A('   Schritt %d (%s) Kanal %d: Pegel %.9g float32-Modell %d, exakt %d, erhalten %d' % (n, w, ch, lv, soll, ex, ist))
        # kein FAIL-Grund: im Rauschbereich um x,5 entscheidet die Rundung der float32-Zwischenschritte, beide Nachbarwerte sind zulaessig
    erg['grenzfaelle'] = len(grenz)
    erg['abweichungen'] = len(abw)
    erg['verglichen'] = n_vergl
    if abw and variante == 'ausgabe':
        fails.append('%d Byte-Abweichungen gegen FloatOutput-Semantik' % len(abw))
    # Abdeckung: kam jeder Bytewert 0..255 am unbeschraenkten Ausgang (Kanal 30, Index 0) vor?
    gesehen = {d['V'][0] for st, _, d in paare if st['ph'] == 2}
    A('Sweep Kanal 30: %d von 256 verschiedenen Byte-Werten gesehen' % len(gesehen))
    erg['sweep_werte'] = len(gesehen)
    if variante == 'ausgabe' and paare and len(gesehen) < 250:
        fails.append('Sweep Kanal 30 zeigt nur %d von 256 Werten' % len(gesehen))
    # Marker und Phase mitgekommen?
    # ---- Lichter / Luefter (nur Plattform dmx)
    if variante == 'ausgabe':
        for st, idx, d in paare:
            V = d['V']
            if st['w'] == 'fade_auf' and V[21] != erwartet_fan(40):
                fails.append('Luefter bei fade_auf: erwartet %d erhalten %d' % (erwartet_fan(40), V[21]))
            elif st['w'] == 'fan_100' and V[21] != erwartet_fan(100):
                fails.append('Luefter bei fan_100: erwartet %d erhalten %d' % (erwartet_fan(100), V[21]))
            elif st['w'] == 'hold_voll':
                if not (V[13] == 255 and V[14] == V[15] == V[16] == 255 and V[21] == 255):
                    fails.append('hold_voll Zyklus %d: Mono %d RGB %d,%d,%d Luefter %d (erwartet 255)' % (st['c'], V[13], V[14], V[15], V[16], V[21]))
                if V[20] != 255:
                    warns.append('hold_voll Zyklus %d: Farbtemperatur-Licht Helligkeit (Kanal 50) = %d, erwartet 255' % (st['c'], V[20]))
            elif st['w'] == 'hold_aus':
                if any(V[k] != 0 for k in (13, 14, 15, 16, 17, 18, 20, 21)):
                    fails.append('hold_aus Zyklus %d: nicht alles 0: %s' % (st['c'], V[13:22]))
        # Rampen: Zeilenfolge des Empfaengers; Fenster = zwischen zwei Abbildern
        pos = {}
        for st, idx, d in paare:
            pos.setdefault(st['c'], {})[st['w']] = (idx, d)
        rampen = []
        for c, w in sorted(pos.items()):
            for (a, b, richtung, name) in (('fade_auf', 'hold_voll', 1, 'auf'), ('fade_ab', 'hold_aus', -1, 'ab')):
                if a not in w or b not in w:
                    continue
                ia, da = w[a]
                ib, db = w[b]
                letzt = {ch: da['V'][ch - 30] for ch in (43, 44, 45, 46, 47, 48, 50, 51)}
                werte = {ch: [letzt[ch]] for ch in letzt}
                verletzt = 0
                for k in range(ia + 1, ib):
                    if ev[k][0] != 'rxc':
                        continue
                    for ch, v in ev[k][1]['tok']:
                        if ch in letzt:
                            if (v - letzt[ch]) * richtung < 0:
                                verletzt += 1
                            letzt[ch] = v
                            werte[ch].append(v)
                # Anfangs- und Endwerte aus den Abbildern
                rampen.append((c, name, verletzt, {ch: len(set(v)) for ch, v in werte.items()},
                               {ch: max([abs(y - x) for x, y in zip(v, v[1:])] or [0]) for ch, v in werte.items()}))
        A('--- Rampen (5 s, Licht 0 -> 100 %% und zurueck), %d ausgewertet ---' % len(rampen))
        for c, name, verletzt, dist, sprung in rampen:
            A('   Zyklus %d %-3s: Rueckschritte %d | verschiedene Werte Mono %d, R %d, G %d, B %d, Luefter %d | groesster Sprung Mono %d, R %d'
              % (c, name, verletzt, dist[43], dist[44], dist[45], dist[46], dist[51], sprung[43], sprung[44]))
            if verletzt:
                fails.append('Rampe %s Zyklus %d: %d Rueckschritte (nicht monoton)' % (name, c, verletzt))
            if dist[43] < 100 and name == 'auf':
                warns.append('Rampe auf Zyklus %d: Mono nur %d verschiedene Werte (Schwelle 100 = Annahme)' % (c, dist[43]))
            if sprung[43] > 8:
                warns.append('Rampe %s Zyklus %d: groesster Sprung Mono %d (> 8 = Annahme)' % (name, c, sprung[43]))
        erg['rampen'] = len(rampen)
        if not rampen:
            fails.append('keine Rampe auswertbar')
    # ---- Rahmen je Sekunde
    fps_fade, fps_ruhe, gaps, maxgap = [], [], 0, 0
    liste = rx[2:-1] if len(rx) > 4 else rx           # erste 2 und letzte Sekunde nicht werten (Anlauf / Abbruch des Mitschnitts)
    for d in liste:
        (fps_fade if d['ph'] in (4, 6) else fps_ruhe).append(d['fps'])
        gaps += d['gaps50']
        maxgap = max(maxgap, d['maxgap'])
    alle = fps_fade + fps_ruhe
    A('--- Rahmen je Sekunde am Empfaenger (%d Sekunden gewertet) ---' % len(alle))
    for name, L in (('Rampen (ph 4/6)', fps_fade), ('uebrige Phasen', fps_ruhe), ('alle', alle)):
        if L:
            A('   %-16s: Median %.1f | kleinster %d | groesster %d | Sekunden < 80 %% des Medians %d' % (
                name, statistics.median(L), min(L), max(L), sum(1 for x in L if x < 0.8 * statistics.median(alle))))
    A('   Luecken > 50 ms zwischen Rahmen: %d, groesste Luecke %d ms' % (gaps, maxgap))
    if alle:
        med = statistics.median(alle)
        erg.update(fps_median=med, fps_min=min(alle), fps_median_fade=statistics.median(fps_fade) if fps_fade else None,
                   fps_median_ruhe=statistics.median(fps_ruhe) if fps_ruhe else None, luecken50=gaps, maxgap=maxgap)
        if variante == 'ausgabe':
            if med < 30:
                fails.append('Rahmen/s Median %.1f < 30 (tx_interval 25 ms = 40/s erwartet; Schwelle = Annahme)' % med)
            if min(alle) < 20:
                fails.append('Rahmen/s kleinster Wert %d < 20' % min(alle))
            if fps_fade and fps_ruhe and statistics.median(fps_fade) < 0.9 * statistics.median(fps_ruhe):
                fails.append('Rahmenrate in den Rampen (%.1f) mehr als 10 %% unter der der uebrigen Phasen (%.1f)' % (statistics.median(fps_fade), statistics.median(fps_ruhe)))
    else:
        fails.append('keine T15RX-Zeilen (Empfaenger nicht gesehen)')
    lo = [d for a, d in ev if a == 'loop']
    if lo:
        A('Schleifenabstand Empfaenger: mittlerer Abstand %.2f ms, groesster %.1f ms' % (statistics.mean(d['mittel'] for d in lo), max(d['max'] for d in lo)))
        erg['loop_max'] = max(d['max'] for d in lo)

    # ---- Ergebnis
    for w in warns:
        A('HINWEIS: ' + w)
    for f in fails:
        A('FEHLER: ' + f)
    if variante == 'dmx512':
        v = 'VERDIKT T15 dmx512 (Vergleichsmessung): %s | Abweichungen vom Modell (uint16 >> 8): %d von %d | Rahmen/s Median %s | vollstaendige Zyklen %d' % (
            'FEHLER: ' + '; '.join(fails) if fails else 'Daten vollstaendig', len(abw), n_vergl, erg.get('fps_median'), len(voll))
    else:
        v = 'VERDIKT T15 ausgabe: %s' % ('PASS' if not fails else 'FAIL (%s)' % '; '.join(fails))
    A(v)
    erg['verdikt'] = v
    erg['fails'] = fails
    erg['warns'] = warns
    return erg, out


def main():
    a = sys.argv[1:]
    if len(a) < 2:
        print(__doc__)
        return 2
    variante = 'ausgabe'
    jpfad = None
    if '--variante' in a:
        variante = a[a.index('--variante') + 1]
    if '--json' in a:
        jpfad = a[a.index('--json') + 1]
    erg, out = auswerten(zeilen(a[0]), zeilen(a[1]), variante)
    print('\n'.join(out))
    if jpfad:
        json.dump(erg, open(jpfad, 'w', encoding='utf-8'), indent=1, default=str)
    return 0 if not erg['fails'] else 1


if __name__ == '__main__':
    sys.exit(main())
