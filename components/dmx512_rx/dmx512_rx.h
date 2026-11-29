#pragma once

#include "esphome/core/component.h"
#include "esphome/core/defines.h"
#include "esphome/core/hal.h"

#ifdef USE_ESP32

#include <vector>
#include <freertos/FreeRTOS.h>
#include <esp_intr_alloc.h>

#ifdef USE_SENSOR
#include "esphome/components/sensor/sensor.h"
#endif
#ifdef USE_BINARY_SENSOR
#include "esphome/components/binary_sensor/binary_sensor.h"
#endif

namespace esphome {
namespace dmx512_rx {

static const uint16_t DMX_SLOTS = 512;
// start code + 512 slots + the null byte the BREAK leaves in the receiver
static const uint16_t DMX_WORK_SIZE = DMX_SLOTS + 2;

/// called for every complete frame with start code 0 - FROM THE INTERRUPT HANDLER, keep it short.
/// The handler runs with ESP_INTR_FLAG_IRAM: the function must be IRAM_ATTR and must only touch RAM.
using FrameIsr = void (*)(const uint8_t *slots, uint16_t count, void *arg);

class DMX512RX : public Component {
 public:
  void set_frame_isr(FrameIsr fn, void *arg) {
    this->frame_isr_arg_ = arg;
    this->frame_isr_ = fn;
  }
  void set_rx_pin(uint8_t pin) { this->rx_pin_ = pin; }
  void set_uart_num(uint8_t num) { this->uart_num_ = num; }
  void set_timeout(uint32_t ms) { this->timeout_ms_ = ms; }
  void set_throttle(uint32_t ms) { this->throttle_ms_ = ms; }
  void set_enable_pin(GPIOPin *pin) { this->enable_pin_ = pin; }
#ifdef USE_SENSOR
  void add_channel_sensor(uint16_t channel, sensor::Sensor *s) {
    ChannelSensor c;
    c.channel = channel;
    c.sensor = s;
    this->channels_.push_back(c);
  }
  void set_frame_rate_sensor(sensor::Sensor *s) { this->frame_rate_sensor_ = s; }
  void set_slots_sensor(sensor::Sensor *s) { this->slots_sensor_ = s; }
#endif
#ifdef USE_BINARY_SENSOR
  void set_signal_binary_sensor(binary_sensor::BinarySensor *s) { this->signal_sensor_ = s; }
#endif

  void setup() override;
  void loop() override;
  void dump_config() override;
  float get_setup_priority() const override { return setup_priority::BUS; }

  /// value of a slot (1..512) in the last complete frame; 0 for slots the frame did not contain
  uint8_t get_channel(uint16_t channel) const {
    if (channel < 1 || channel > this->snap_len_)
      return 0;
    return this->snap_[channel - 1];
  }
  bool has_signal() const { return this->signal_; }
  /// number of slots in the last complete frame
  uint16_t get_slots() const { return this->snap_len_; }
  uint32_t get_frame_count() const { return this->seen_frames_; }
  uint32_t get_break_count() const { return this->breaks_; }
  uint32_t get_overflow_count() const { return this->overflows_; }
  uint32_t get_other_start_code_count() const { return this->other_start_codes_; }
  /// BREAKs handled so late that the frame boundary could not be proven (both frames dropped)
  uint32_t get_late_break_count() const { return this->late_breaks_; }
  /// how often the receiver was seen in state 0..15 with RXD low (index 0..15) / high (16..31) when a BREAK was handled
  uint32_t get_break_state_count(uint8_t i) const { return i < 32 ? this->brk_state_[i] : 0; }
  void set_rx_idle_state(uint8_t s) { this->rx_idle_state_ = s; }
  /// frames not delivered because their length differed from the frame before
  uint32_t get_length_change_count() const { return this->length_changes_; }

 protected:
  static void isr(void *arg);
  void finish_frame_(bool by_break);

  uint8_t rx_pin_{0};
  uint8_t uart_num_{1};
  uint32_t timeout_ms_{1000};
  uint32_t throttle_ms_{100};
  GPIOPin *enable_pin_{nullptr};
  void *hw_{nullptr};
  intr_handle_t intr_{nullptr};
  portMUX_TYPE lock_ = portMUX_INITIALIZER_UNLOCKED;
  FrameIsr frame_isr_{nullptr};
  void *frame_isr_arg_{nullptr};

  // written by the interrupt handler
  volatile uint16_t idx_{0};
  volatile bool sync_{false};
  volatile uint32_t breaks_{0};
  volatile uint32_t overflows_{0};
  volatile uint32_t other_start_codes_{0};
  volatile uint32_t late_breaks_{0};
  volatile uint32_t length_changes_{0};
  volatile uint16_t last_slots_{0xFFFF};
  volatile uint32_t brk_state_[32]{};
  uint8_t rx_idle_state_{0};
  volatile uint32_t done_seq_{0};
  volatile uint16_t done_len_{0};
  uint8_t work_[DMX_WORK_SIZE];
  uint8_t done_[DMX_SLOTS];

  // main loop only
  uint8_t snap_[DMX_SLOTS];
  uint16_t snap_len_{0};
  uint32_t seen_seq_{0};
  uint32_t seen_frames_{0};
  uint32_t last_frame_ms_{0};
  bool signal_{false};
  uint16_t idle_idx_{0};
  uint32_t idle_breaks_{0};
  uint32_t idle_since_{0};
  uint32_t stat_ms_{0};
  uint32_t stat_frames_{0};

#ifdef USE_SENSOR
  struct ChannelSensor {
    uint16_t channel{1};
    sensor::Sensor *sensor{nullptr};
    uint8_t last{0};
    uint32_t last_ms{0};
    bool published{false};
  };
  std::vector<ChannelSensor> channels_;
  sensor::Sensor *frame_rate_sensor_{nullptr};
  sensor::Sensor *slots_sensor_{nullptr};
  int32_t slots_published_{-1};
#endif
#ifdef USE_BINARY_SENSOR
  binary_sensor::BinarySensor *signal_sensor_{nullptr};
#endif
};

}  // namespace dmx512_rx
}  // namespace esphome

#endif  // USE_ESP32
