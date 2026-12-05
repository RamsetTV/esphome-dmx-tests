// T14: ESP32 als RDM-Controller ("Pult") gegen einen RDM-Responder (ESPHome-Antrag #23522, esp_dmx KoenBreeman 56a9ba4e).
// Die Komponente `dmx` (mode tx) installiert nur den Treiber (sendet selbst nichts). DMX-Rahmen UND RDM-Anfragen laufen hier
// in EINEM eigenen FreeRTOS-Task nacheinander (kein zweiter Aufrufer am Treiber, keine gegenseitige Blockade):
//   - alle 30 ms ein DMX-Rahmen (513 Bytes = Startcode + 512 Kanaele, dauert ~23 ms), dazwischen genau EIN RDM-Schritt je Durchlauf
//   - Entdeckung alle 20 s, danach je gefundener fremder UID: DEVICE_INFO, SOFTWARE_VERSION_LABEL, GET 0x8001/2/3, SET 0x8001 (40/41), GET 0x8001
//   - GET QUEUED_MESSAGE (0x0020, Status-Typ 0x02) erst nach 90 s Laufzeit, danach alle 30 s (abschaltbar ueber den Schalter)
// GESPERRTER BEREICH: Kanal 1-13 immer 0 (Puffer nt_eig.buf, vor JEDEM Rahmen genullt, Nebelwache 1x je Sekunde).
// SICHERHEIT: alle Anfragen laufen durch nt14_anfrage(); dort wird alles verworfen ausser GET beliebiger PIDs und SET 0x8001 (2 Byte)
// an eine UNICAST-UID (nie Broadcast). Discovery-Befehle kommen nur aus der Bibliothek (DISC_UNIQUE_BRANCH / MUTE / UN_MUTE).
#pragma once
#include "dmx_nachtest2.h"
#include "rdm/controller.h"
#include "rdm/controller/include/utils.h"
#include "rdm/include/driver.h"
#include "rdm/include/uid.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const dmx_port_t NT14_PORT = (dmx_port_t) 1;
static const uint32_t NT14_RAHMEN_MS = 30;
static const uint32_t NT14_DISC_MS = 20000;
static const uint32_t NT14_Q_START_MS = 200000;  // erst ~7 normale Durchlaeufe, dann der Absturztest
static const uint32_t NT14_Q_PERIODE_MS = 30000;
static const int NT14_MAX_UIDS = 8;
static const rdm_pid_t NT14_PID_A = 0x8001, NT14_PID_B = 0x8002, NT14_PID_C = 0x8003;

struct Nt14 {
  volatile uint32_t rahmen = 0, rahmen_vor = 0, rdm_ok = 0, rdm_fehler = 0, nack = 0, sek = 0;
  volatile int n_uids = 0;
  volatile bool q_aktiv = true;       // Schalter "RDM Queued-Test"
  volatile bool gestartet = false;
  rdm_uid_t uids[NT14_MAX_UIDS];
  uint32_t set_wechsel = 0;
};
static Nt14 nt14;

static inline const char *nt14_typ(uint8_t t) {
  switch (t) {
    case RDM_RESPONSE_TYPE_ACK: return "ACK";
    case RDM_RESPONSE_TYPE_ACK_TIMER: return "ACK_TIMER";
    case RDM_RESPONSE_TYPE_NACK_REASON: return "NACK";
    case RDM_RESPONSE_TYPE_ACK_OVERFLOW: return "ACK_OVERFLOW";
    case RDM_RESPONSE_TYPE_INVALID: return "UNGUELTIG";
    case RDM_RESPONSE_TYPE_NONE: return "KEINE_ANTWORT";
    default: return "?";
  }
}

static inline const char *nt14_nr(unsigned r) {
  switch (r) {
    case 0x0000: return "UNKNOWN_PID";
    case 0x0001: return "FORMAT_ERROR";
    case 0x0002: return "HARDWARE_FAULT";
    case 0x0003: return "PROXY_REJECT";
    case 0x0004: return "WRITE_PROTECT";
    case 0x0005: return "UNSUPPORTED_COMMAND_CLASS";
    case 0x0006: return "DATA_OUT_OF_RANGE";
    case 0x0007: return "BUFFER_FULL";
    case 0x0008: return "PACKET_SIZE_UNSUPPORTED";
    case 0x0009: return "SUB_DEVICE_OUT_OF_RANGE";
    default: return "?";
  }
}

static inline bool nt14_eigene_uid(const rdm_uid_t &u) { return rdm_uid_is_eq(&u, rdm_uid_get(NT14_PORT)); }

// Einziger Weg, eine Anfrage zu senden. Sicherheitsregeln siehe Kopf.
static size_t nt14_anfrage(const char *name, const rdm_uid_t &uid, rdm_cc_t cc, rdm_pid_t pid, const char *req_fmt, const void *req_pd,
                           size_t req_pdl, const char *resp_fmt, void *resp, size_t resp_size, rdm_ack_t *ack) {
  const bool get = (cc == RDM_CC_GET_COMMAND);
  const bool set_ok = (cc == RDM_CC_SET_COMMAND && pid == NT14_PID_A && req_pdl == 2);
  if (rdm_uid_is_broadcast(&uid) || (!get && !set_ok) || nt14_eigene_uid(uid)) {
    ESP_LOGE("rdmtest", "RDMTEST: BLOCKIERT %s uid=" UIDSTR " cc=0x%02x pid=0x%04x (Sicherheitsregel)", name, UID2STR(uid), (unsigned) cc,
             (unsigned) pid);
    memset(ack, 0, sizeof(*ack));
    ack->type = RDM_RESPONSE_TYPE_NONE;
    return 0;
  }
  rdm_request_t rq = {};
  rq.dest_uid = &uid;
  rq.sub_device = RDM_SUB_DEVICE_ROOT;
  rq.cc = cc;
  rq.pid = pid;
  rq.format = req_fmt;
  rq.pd = req_pd;
  rq.pdl = req_pdl;
  memset(ack, 0, sizeof(*ack));
  const size_t r = rdm_send_request(NT14_PORT, &rq, resp_fmt, resp, resp_size, ack);
  if (ack->type == RDM_RESPONSE_TYPE_ACK) {
    nt14.rdm_ok++;
  } else {
    if (ack->type == RDM_RESPONSE_TYPE_NACK_REASON) nt14.nack++;
    nt14.rdm_fehler++;
  }
  char extra[48] = "";
  if (ack->type == RDM_RESPONSE_TYPE_NACK_REASON) {
    snprintf(extra, sizeof(extra), " grund=0x%04x(%s)", (unsigned) ack->nack_reason, nt14_nr(ack->nack_reason));
  } else if (ack->type == RDM_RESPONSE_TYPE_ACK_TIMER) {
    snprintf(extra, sizeof(extra), " timer_ticks=%u", (unsigned) ack->timer);
  } else if (ack->type == RDM_RESPONSE_TYPE_ACK || ack->type == RDM_RESPONSE_TYPE_ACK_OVERFLOW) {
    snprintf(extra, sizeof(extra), " pdl=%u", (unsigned) ack->pdl);
  }
  ESP_LOGW("rdmtest", "RDMTEST: %s uid=" UIDSTR " ret=%u typ=%s(0x%02x) dmxerr=%d groesse=%u%s", name, UID2STR(uid), (unsigned) r,
           nt14_typ(ack->type), (unsigned) ack->type, (int) ack->err, (unsigned) ack->size, extra);
  return r;
}

static void nt14_rahmen_senden() {
  nt_eigen_init();
  if (!dmx_wait_sent(NT14_PORT, pdMS_TO_TICKS(30))) {
    nt_eig.fehler++;
    return;
  }
  memset(nt_eig.buf + 1, 0, 13);  // Kanal 1-13 (gesperrter Bereich) immer 0
  nt_eig.buf[0] = 0;
  nt_eig.buf[30] = 77;
  nt_eig.buf[60] = 120;
  nt_eig.buf[22] = (uint8_t) (++nt_eig.zaehler & 0xFF);
  const size_t n = 513;
  dmx_write(NT14_PORT, nt_eig.buf, n);
  const size_t s = dmx_send_num(NT14_PORT, n);
  if (s == n) {
    nt_eig.gesendet++;
    nt14.rahmen++;
  } else {
    nt_eig.fehler++;
  }
}

static void nt14_log_uid_test(const rdm_uid_t &u, int schritt, uint32_t *cat_merker) {
  rdm_ack_t ack;
  switch (schritt) {
    case 0: {
      rdm_device_info_t di;
      memset(&di, 0, sizeof(di));
      const size_t r = rdm_send_get_device_info(NT14_PORT, &u, RDM_SUB_DEVICE_ROOT, &di, &ack);
      if (ack.type == RDM_RESPONSE_TYPE_ACK) nt14.rdm_ok++; else { nt14.rdm_fehler++; if (ack.type == RDM_RESPONSE_TYPE_NACK_REASON) nt14.nack++; }
      if (ack.type == RDM_RESPONSE_TYPE_ACK) {
        *cat_merker = di.product_category;
        ESP_LOGW("rdmtest", "RDMTEST: DEVICE_INFO uid=" UIDSTR " ret=%u typ=ACK modell=0x%04x kategorie=0x%04x sw_id=0x%08x footprint=%u persona=%u/%u dmx_start=%u subdevices=%u sensoren=%u",
                 UID2STR(u), (unsigned) r, (unsigned) di.model_id, (unsigned) di.product_category, (unsigned) di.software_version_id,
                 (unsigned) di.footprint, (unsigned) di.personality.current, (unsigned) di.personality.count, (unsigned) di.dmx_start_address,
                 (unsigned) di.sub_device_count, (unsigned) di.sensor_count);
      } else {
        *cat_merker = 0;
        ESP_LOGW("rdmtest", "RDMTEST: DEVICE_INFO uid=" UIDSTR " ret=%u typ=%s(0x%02x) grund=0x%04x dmxerr=%d groesse=%u", UID2STR(u), (unsigned) r,
                 nt14_typ(ack.type), (unsigned) ack.type, ack.type == RDM_RESPONSE_TYPE_NACK_REASON ? (unsigned) ack.nack_reason : 0u, (int) ack.err,
                 (unsigned) ack.size);
      }
      break;
    }
    case 1: {
      char label[RDM_ASCII_SIZE_MAX + 1];
      memset(label, 0, sizeof(label));
      const size_t r = rdm_send_get_software_version_label(NT14_PORT, &u, RDM_SUB_DEVICE_ROOT, label, RDM_ASCII_SIZE_MAX, &ack);
      if (ack.type == RDM_RESPONSE_TYPE_ACK) nt14.rdm_ok++; else { nt14.rdm_fehler++; if (ack.type == RDM_RESPONSE_TYPE_NACK_REASON) nt14.nack++; }
      label[RDM_ASCII_SIZE_MAX] = 0;
      ESP_LOGW("rdmtest", "RDMTEST: SW_LABEL uid=" UIDSTR " ret=%u typ=%s(0x%02x) text='%s'%s", UID2STR(u), (unsigned) r, nt14_typ(ack.type),
               (unsigned) ack.type, label, ack.type == RDM_RESPONSE_TYPE_NACK_REASON ? " (NACK)" : "");
      break;
    }
    default: break;
  }
}

static void nt14_get_pid(const rdm_uid_t &u, rdm_pid_t pid, const char *name, int *wert_aus) {
  rdm_ack_t ack;
  uint16_t w = 0;
  const size_t r = nt14_anfrage(name, u, RDM_CC_GET_COMMAND, pid, nullptr, nullptr, 0, "w", &w, sizeof(w), &ack);
  if (ack.type == RDM_RESPONSE_TYPE_ACK && r > 0) {
    ESP_LOGW("rdmtest", "RDMTEST: %s wert=%u", name, (unsigned) w);
    if (wert_aus) *wert_aus = (int) w;
  } else if (wert_aus) {
    *wert_aus = -1;
  }
}

// Die Zustandsmaschine: ein Schritt je Aufruf. schritt: 0 Disc, danach je UID 7 Schritte (+ Queued), dann Ruhe bis zur naechsten Disc.
struct Nt14Zustand {
  uint32_t t_start = 0, t_disc = 0, t_q = 0, t_letzte_disc = 0;
  int uid_idx = -1, schritt = 0;
  uint32_t kategorie = 0;
  bool set_erlaubt = false;
  bool q_in_diesem_lauf = false;
};
static Nt14Zustand nt14z;

static void nt14_rdm_schritt() {
  Nt14Zustand &z = nt14z;
  const uint32_t jetzt = esphome::millis();
  if (z.uid_idx < 0) {
    if (jetzt - z.t_letzte_disc < NT14_DISC_MS) return;
    z.t_letzte_disc = jetzt;
    rdm_uid_t gefunden[NT14_MAX_UIDS];
    memset(gefunden, 0, sizeof(gefunden));
    const int n = rdm_discover_devices_simple(NT14_PORT, gefunden, NT14_MAX_UIDS);
    const uint32_t dauer = esphome::millis() - jetzt;
    int m = n > NT14_MAX_UIDS ? NT14_MAX_UIDS : n;
    if (m < 0) m = 0;
    nt14.n_uids = n;
    if (n > 0) nt14.rdm_ok++;
    ESP_LOGW("rdmtest", "RDMTEST: DISCOVERY gefunden=%d dauer_ms=%u", n, (unsigned) dauer);
    int fremd = 0;
    for (int i = 0; i < m; i++) {
      nt14.uids[i] = gefunden[i];
      ESP_LOGW("rdmtest", "RDMTEST: UID %d " UIDSTR "%s", i, UID2STR(gefunden[i]), nt14_eigene_uid(gefunden[i]) ? " (eigene, uebersprungen)" : "");
      if (!nt14_eigene_uid(gefunden[i])) fremd++;
    }
    if (fremd > 0) {
      z.uid_idx = 0;
      z.schritt = 0;
      z.q_in_diesem_lauf = nt14.q_aktiv && (jetzt - z.t_start >= NT14_Q_START_MS) && (jetzt >= z.t_q);
      // erst den ersten fremden Eintrag nehmen
      while (z.uid_idx < m && nt14_eigene_uid(nt14.uids[z.uid_idx])) z.uid_idx++;
      if (z.uid_idx >= m) z.uid_idx = -1;
    }
    return;
  }
  const int m = nt14.n_uids > NT14_MAX_UIDS ? NT14_MAX_UIDS : nt14.n_uids;
  if (z.uid_idx >= m) { z.uid_idx = -1; return; }
  const rdm_uid_t u = nt14.uids[z.uid_idx];
  rdm_ack_t ack;
  switch (z.schritt) {
    case 0: nt14_log_uid_test(u, 0, &z.kategorie); break;
    case 1: nt14_log_uid_test(u, 1, &z.kategorie); break;
    case 2: nt14_get_pid(u, NT14_PID_A, "GET_0x8001", nullptr); break;
    case 3: nt14_get_pid(u, NT14_PID_B, "GET_0x8002", nullptr); break;
    case 4: nt14_get_pid(u, NT14_PID_C, "GET_0x8003", nullptr); break;
    case 5: {
      // SET 0x8001 nur an ein Datengeraet (Kategorie 0x0800 laut DEVICE_INFO), abwechselnd 40 / 41, nur Unicast
      if (z.kategorie != 0x0800) {
        ESP_LOGW("rdmtest", "RDMTEST: SET_0x8001 uid=" UIDSTR " uebersprungen (Kategorie 0x%04x, nur 0x0800 erlaubt)", UID2STR(u), (unsigned) z.kategorie);
        break;
      }
      const uint16_t wert = (nt14.set_wechsel++ & 1) ? 41 : 40;
      nt14_anfrage("SET_0x8001", u, RDM_CC_SET_COMMAND, NT14_PID_A, "w", &wert, sizeof(wert), nullptr, nullptr, 0, &ack);
      ESP_LOGW("rdmtest", "RDMTEST: SET_0x8001 gesendet wert=%u", (unsigned) wert);
      break;
    }
    case 6: nt14_get_pid(u, NT14_PID_A, "GET_0x8001_nach_SET", nullptr); break;
    case 7: {
      if (z.q_in_diesem_lauf) {
        const uint8_t status_typ = 0x02;
        ESP_LOGW("rdmtest", "RDMTEST: QUEUED_MESSAGE wird gesendet (Status-Typ 0x02) an " UIDSTR " - Responder koennte abstuerzen (esp_dmx#229)", UID2STR(u));
        nt14_anfrage("GET_QUEUED_MESSAGE", u, RDM_CC_GET_COMMAND, RDM_PID_QUEUED_MESSAGE, "b", &status_typ, 1, nullptr, nullptr, 0, &ack);
      }
      break;
    }
    default: break;
  }
  z.schritt++;
  if (z.schritt > 7) {
    z.schritt = 0;
    do { z.uid_idx++; } while (z.uid_idx < m && nt14_eigene_uid(nt14.uids[z.uid_idx]));
    if (z.uid_idx >= m) {
      z.uid_idx = -1;
      if (z.q_in_diesem_lauf) z.t_q = esphome::millis() + NT14_Q_PERIODE_MS;
    }
  }
}

static void nt14_task(void *) {
  while (!dmx_driver_is_installed(NT14_PORT)) vTaskDelay(pdMS_TO_TICKS(100));
  ESP_LOGW("rdmtest", "RDMTEST: START eigene_uid=" UIDSTR " rahmen_ms=%u disc_ms=%u queued_start_ms=%u queued_periode_ms=%u", UID2STR(*rdm_uid_get(NT14_PORT)),
           (unsigned) NT14_RAHMEN_MS, (unsigned) NT14_DISC_MS, (unsigned) NT14_Q_START_MS, (unsigned) NT14_Q_PERIODE_MS);
  nt14z.t_start = esphome::millis();
  nt14z.t_letzte_disc = nt14z.t_start - NT14_DISC_MS + 3000;   // erste Entdeckung nach 3 s
  nt14z.t_q = nt14z.t_start + NT14_Q_START_MS;
  uint32_t letzter_rahmen = 0;
  while (true) {
    const uint32_t jetzt = esphome::millis();
    if (jetzt - letzter_rahmen >= NT14_RAHMEN_MS) {
      letzter_rahmen = jetzt;
      nt14_rahmen_senden();
      // direkt nach einem Rahmen genau einen RDM-Schritt (blockiert hoechstens die Dauer dieser Anfrage; Entdeckung einige Sekunden)
      nt14_rdm_schritt();
    }
    vTaskDelay(1);
  }
}

static inline void nt14_start() {
  if (nt14.gestartet) return;
  nt14.gestartet = true;
  nt_eigen_init();
  xTaskCreate(nt14_task, "nt14", 10240, nullptr, 5, nullptr);
}

// 1x je Sekunde aus interval
static inline void nt14_sekunde() {
  nt14.sek++;
  const uint32_t r = nt14.rahmen - nt14.rahmen_vor;
  nt14.rahmen_vor = nt14.rahmen;
  ESP_LOGW("rdmtest", "RDMTEST: sek=%u rahmen=%u rdm_ok=%u rdm_fehler=%u uids=%d nack=%u rahmen_je_s=%u q_aktiv=%d", (unsigned) nt14.sek,
           (unsigned) nt14.rahmen, (unsigned) nt14.rdm_ok, (unsigned) nt14.rdm_fehler, (int) nt14.n_uids, (unsigned) nt14.nack, (unsigned) r,
           nt14.q_aktiv ? 1 : 0);
  nt_eigen_wache_bericht(512);
}
