"""DMX512 receiver for ESP32 (ESPHome external component).

Reads a DMX512 universe from an RS-485 transceiver on a hardware UART and exposes
single slots as sensors, plus a signal binary sensor and diagnostics.

The UART is driven directly (own interrupt handler), because the frame boundary
of DMX is the BREAK and the bytes of the previous frame have to be taken out of
the receive FIFO at exactly that moment.
"""
import esphome.codegen as cg
import esphome.config_validation as cv
from esphome import pins
from esphome.components import esp32
from esphome.const import CONF_ENABLE_PIN, CONF_ID, CONF_RX_PIN, CONF_THROTTLE, CONF_TIMEOUT

CODEOWNERS = []
DEPENDENCIES = ["esp32"]

CONF_DMX512_RX_ID = "dmx512_rx_id"
CONF_UART_NUM = "uart_num"

dmx512_rx_ns = cg.esphome_ns.namespace("dmx512_rx")
DMX512RX = dmx512_rx_ns.class_("DMX512RX", cg.Component)

CONFIG_SCHEMA = cv.All(
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(DMX512RX),
            cv.Required(CONF_RX_PIN): pins.internal_gpio_input_pin_number,
            # direction pin of a half-duplex transceiver (DE and /RE tied together): held LOW = receive
            cv.Optional(CONF_ENABLE_PIN): pins.gpio_output_pin_schema,
            # hardware UART; UART0 is normally the logger, an ESPHome `uart:` entry takes the next free one
            cv.Optional(CONF_UART_NUM, default=1): cv.int_range(min=0, max=2),
            # no valid frame for this long = signal lost (DMX512: 1 s)
            cv.Optional(CONF_TIMEOUT, default="1s"): cv.positive_time_period_milliseconds,
            # shortest time between two state updates of the same slot sensor
            cv.Optional(CONF_THROTTLE, default="100ms"): cv.positive_time_period_milliseconds,
        }
    ).extend(cv.COMPONENT_SCHEMA),
    cv.only_on_esp32,
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    cg.add(var.set_rx_pin(config[CONF_RX_PIN]))
    cg.add(var.set_uart_num(config[CONF_UART_NUM]))
    cg.add(var.set_timeout(config[CONF_TIMEOUT]))
    cg.add(var.set_throttle(config[CONF_THROTTLE]))
    if CONF_ENABLE_PIN in config:
        pin = await cg.gpio_pin_expression(config[CONF_ENABLE_PIN])
        cg.add(var.set_enable_pin(pin))
    # newer ESPHome versions leave unused ESP-IDF components out of the build
    if hasattr(esp32, "include_builtin_idf_component"):
        esp32.include_builtin_idf_component("esp_driver_uart")
