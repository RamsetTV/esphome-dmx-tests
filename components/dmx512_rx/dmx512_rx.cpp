#include "dmx512_rx.h"

#ifdef USE_ESP32

#include "esphome/core/log.h"

#include <cstring>
#include <driver/uart.h>
#include <hal/gpio_ll.h>
#include <hal/uart_ll.h>
#include <soc/uart_periph.h>

namespace esphome {
namespace dmx512_rx {

static const char *const TAG = "dmx512_rx";

#ifndef UART_LL_INTR_MASK
#define UART_LL_INTR_MASK 0x7ffff
#endif

// interrupts the receiver uses
static const uint32_t RX_INTR_MASK =
    UART_INTR_RXFIFO_FULL | UART_INTR_RXFIFO_TOUT | UART_INTR_BRK_DET | UART_INTR_RXFIFO_OVF;
// fetch from the FIFO at the latest when this many bytes wait (FIFO depth is 128)
static const uint16_t RX_FULL_THRESHOLD = 32;
// ... or when the line has been idle for about two characters (unit: bit times)
static const uint16_t RX_TIMEOUT_BITS = 22;
// a frame that is not followed by a BREAK is taken as complete after this idle time
static const uint32_t IDLE_FINISH_MS = 100;
// statistics window
static const uint32_t STAT_MS = 5000;

// Runs in the interrupt handler (IRAM). Called with the bytes of one frame in work_: [start code][slot 1]...[slot n], and - when the frame
// was ended by a BREAK - one more null byte, which the receiver stores for the BREAK itself.
void IRAM_ATTR DMX512RX::finish_frame_(bool by_break) {
  uint16_t len = this->idx_;
  if (by_break && len > 0)
    len--;
  if (this->sync_ && len >= 1) {
    if (this->work_[0] == 0x00) {
      uint16_t slots = len - 1;
      if (slots > DMX_SLOTS)
        slots = DMX_SLOTS;
      // One BREAK flag can stand for two BREAKs if the handler was held off for more than a whole frame; the
      // line check cannot see that. A frame is therefore only passed on when its length is the one the frame
      // before it had; the first frame after a length change is counted and not delivered.
      if (by_break && slots != this->last_slots_) {
        this->last_slots_ = slots;
        this->length_changes_ = this->length_changes_ + 1;
        this->idx_ = 0;
        this->sync_ = true;
        return;
      }
      portENTER_CRITICAL_SAFE(&this->lock_);
      for (uint16_t i = 0; i < slots; i++)
        this->done_[i] = this->work_[i + 1];
      this->done_len_ = slots;
      this->done_seq_ = this->done_seq_ + 1;
      portEXIT_CRITICAL_SAFE(&this->lock_);
      if (this->frame_isr_ != nullptr)
        this->frame_isr_(&this->work_[1], slots, this->frame_isr_arg_);
    } else {
      // RDM, text packets, manufacturer start codes: not for us
      this->other_start_codes_ = this->other_start_codes_ + 1;
    }
  }
  this->idx_ = 0;
  if (by_break)
    this->sync_ = true;
}

void IRAM_ATTR DMX512RX::isr(void *arg) {
  auto *self = static_cast<DMX512RX *>(arg);
  auto *hw = static_cast<uart_dev_t *>(self->hw_);
  for (uint8_t pass = 0; pass < 8; pass++) {
    const uint32_t status = uart_ll_get_intsts_mask(hw);
    if (status == 0)
      break;
    // The UART reports a BREAK as an event, not as a position in the data. The frame boundary is only known
    // for certain if no byte of the next frame can be in the FIFO yet. That holds exactly while the line is
    // still inside the BREAK: RXD low AND the receiver not busy with a character (a low level alone could also
    // be a data bit of the next frame). The status register gives both in one read, taken before the byte count.
    bool boundary_proven = false;
    if (status & UART_INTR_BRK_DET) {
#if CONFIG_IDF_TARGET_ESP32
      const uint32_t st = hw->status.val;              // UART_STATUS: RXD = bit 15, receiver state = bits 11..8
      const uint32_t rxd = (st >> 15) & 1;
      const uint32_t rx_state = (st >> 8) & 0xF;       // 0 = idle
      self->brk_state_[rx_state + (rxd ? 16 : 0)] = self->brk_state_[rx_state + (rxd ? 16 : 0)] + 1;
      boundary_proven = rxd == 0 && rx_state == self->rx_idle_state_;
#else
      // other chips: receiver state lives in another register - not implemented yet, level only (weaker)
      boundary_proven = gpio_ll_get_level(&GPIO, self->rx_pin_) == 0;
#endif
    }
    uint32_t n = uart_ll_get_rxfifo_len(hw);
    while (n--) {
      uint8_t b;
      uart_ll_read_rxfifo(hw, &b, 1);
      uint16_t i = self->idx_;
      if (i < DMX_WORK_SIZE) {
        self->work_[i] = b;
        self->idx_ = i + 1;
      }
    }
    if (status & UART_INTR_RXFIFO_OVF) {
      // bytes were lost: throw the frame away and wait for the next BREAK
      uart_ll_rxfifo_rst(hw);
      self->idx_ = 0;
      self->sync_ = false;
      self->overflows_ = self->overflows_ + 1;
    }
    if (status & UART_INTR_BRK_DET) {
      if (boundary_proven) {
        self->finish_frame_(true);
      } else {
        // Handled too late: old and new frame may be mixed. Do not guess - drop both and resynchronise
        // at the next BREAK.
        self->idx_ = 0;
        self->sync_ = false;
        self->last_slots_ = 0xFFFF;
        self->late_breaks_ = self->late_breaks_ + 1;
      }
      self->breaks_ = self->breaks_ + 1;
    }
    uart_ll_clr_intsts_mask(hw, status);
  }
}

void DMX512RX::setup() {
  if (this->enable_pin_ != nullptr) {
    this->enable_pin_->setup();
    this->enable_pin_->digital_write(false);  // DE low, /RE low: receive
  }

  const uart_port_t port = static_cast<uart_port_t>(this->uart_num_);
  uart_config_t cfg{};
  cfg.baud_rate = 250000;
  cfg.data_bits = UART_DATA_8_BITS;
  cfg.parity = UART_PARITY_DISABLE;
  cfg.stop_bits = UART_STOP_BITS_2;
  cfg.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;
  cfg.source_clk = UART_SCLK_DEFAULT;
  esp_err_t err = uart_param_config(port, &cfg);
  if (err != ESP_OK) {
    ESP_LOGE(TAG, "uart_param_config failed: %s", esp_err_to_name(err));
    this->mark_failed();
    return;
  }
  err = uart_set_pin(port, UART_PIN_NO_CHANGE, this->rx_pin_, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
  if (err != ESP_OK) {
    ESP_LOGE(TAG, "uart_set_pin failed: %s", esp_err_to_name(err));
    this->mark_failed();
    return;
  }

  uart_dev_t *hw = UART_LL_GET_HW(port);
  this->hw_ = (void *) hw;  // uart_dev_t is a volatile struct
  uart_ll_disable_intr_mask(hw, UART_LL_INTR_MASK);
  uart_ll_set_rxfifo_full_thr(hw, RX_FULL_THRESHOLD);
  uart_ll_set_rx_tout(hw, RX_TIMEOUT_BITS);
  uart_ll_rxfifo_rst(hw);
  uart_ll_clr_intsts_mask(hw, UART_LL_INTR_MASK);
  // IRAM + level 3: the handler must also run while the flash cache is disabled (flash writes) and may
  // interrupt lower-priority handlers - otherwise the 128-byte FIFO can overflow at full frame rate.
  // Everything it touches lives in IRAM / DRAM; a frame hook set with set_frame_isr() must be IRAM_ATTR too.
  err = esp_intr_alloc(uart_periph_signal[port].irq, ESP_INTR_FLAG_IRAM | ESP_INTR_FLAG_LEVEL3, &DMX512RX::isr, this,
                       &this->intr_);
  if (err != ESP_OK) {
    ESP_LOGE(TAG, "esp_intr_alloc failed: %s", esp_err_to_name(err));
    this->mark_failed();
    return;
  }
  uart_ll_ena_intr_mask(hw, RX_INTR_MASK);

#ifdef USE_BINARY_SENSOR
  if (this->signal_sensor_ != nullptr)
    this->signal_sensor_->publish_initial_state(false);
#endif
}

void DMX512RX::loop() {
  const uint32_t now = millis();

  // A frame without a BREAK behind it (sender stopped, or pauses for a long time): close it after a while.
  const uint16_t idx = this->idx_;
  const uint32_t breaks = this->breaks_;
  if (idx != this->idle_idx_ || breaks != this->idle_breaks_) {
    this->idle_idx_ = idx;
    this->idle_breaks_ = breaks;
    this->idle_since_ = now;
  } else if (idx > 0 && now - this->idle_since_ > IDLE_FINISH_MS) {
    portENTER_CRITICAL(&this->lock_);
    if (this->idx_ == idx && this->breaks_ == breaks)
      this->finish_frame_(false);
    portEXIT_CRITICAL(&this->lock_);
    this->idle_idx_ = 0;
  }

  // take over a new frame
  bool fresh = false;
  portENTER_CRITICAL(&this->lock_);
  if (this->done_seq_ != this->seen_seq_) {
    this->seen_frames_ += this->done_seq_ - this->seen_seq_;
    this->seen_seq_ = this->done_seq_;
    this->snap_len_ = this->done_len_;
    memcpy(this->snap_, this->done_, this->snap_len_);
    fresh = true;
  }
  portEXIT_CRITICAL(&this->lock_);

  if (fresh) {
    this->last_frame_ms_ = now;
    if (!this->signal_) {
      this->signal_ = true;
      ESP_LOGI(TAG, "DMX signal present, %u slots", this->snap_len_);
#ifdef USE_BINARY_SENSOR
      if (this->signal_sensor_ != nullptr)
        this->signal_sensor_->publish_state(true);
#endif
    }
  } else if (this->signal_ && now - this->last_frame_ms_ > this->timeout_ms_) {
    this->signal_ = false;
    ESP_LOGW(TAG, "DMX signal lost");
#ifdef USE_BINARY_SENSOR
    if (this->signal_sensor_ != nullptr)
      this->signal_sensor_->publish_state(false);
#endif
  }

#ifdef USE_SENSOR
  if (this->signal_) {
    for (auto &c : this->channels_) {
      const uint8_t v = this->get_channel(c.channel);
      if (c.published && (v == c.last || now - c.last_ms < this->throttle_ms_))
        continue;
      c.last = v;
      c.last_ms = now;
      c.published = true;
      c.sensor->publish_state(v);
    }
    if (this->slots_sensor_ != nullptr && this->slots_published_ != this->snap_len_) {
      this->slots_published_ = this->snap_len_;
      this->slots_sensor_->publish_state(this->snap_len_);
    }
  }
#endif

  if (now - this->stat_ms_ >= STAT_MS) {
    const float hz = (this->seen_frames_ - this->stat_frames_) * 1000.0f / (now - this->stat_ms_);
    this->stat_ms_ = now;
    this->stat_frames_ = this->seen_frames_;
#ifdef USE_SENSOR
    if (this->frame_rate_sensor_ != nullptr)
      this->frame_rate_sensor_->publish_state(hz);
#endif
    ESP_LOGV(TAG, "%.1f frames/s, %u slots, %u breaks, %u overflows, %u other start codes", hz, this->snap_len_,
             (unsigned) this->breaks_, (unsigned) this->overflows_, (unsigned) this->other_start_codes_);
  }
}

void DMX512RX::dump_config() {
  ESP_LOGCONFIG(TAG, "DMX512 receiver:");
  ESP_LOGCONFIG(TAG, "  UART: %u, RX pin: GPIO%u", this->uart_num_, this->rx_pin_);
  LOG_PIN("  Direction pin (held low): ", this->enable_pin_);
  ESP_LOGCONFIG(TAG, "  Signal timeout: %u ms, sensor throttle: %u ms", (unsigned) this->timeout_ms_,
                (unsigned) this->throttle_ms_);
  if (this->is_failed())
    ESP_LOGE(TAG, "  Setup failed");
}

}  // namespace dmx512_rx
}  // namespace esphome

#endif  // USE_ESP32
