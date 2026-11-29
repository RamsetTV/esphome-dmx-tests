import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import binary_sensor
from esphome.const import DEVICE_CLASS_CONNECTIVITY, ENTITY_CATEGORY_DIAGNOSTIC

from . import CONF_DMX512_RX_ID, DMX512RX

DEPENDENCIES = ["dmx512_rx"]

# on while valid DMX frames arrive
CONFIG_SCHEMA = binary_sensor.binary_sensor_schema(
    device_class=DEVICE_CLASS_CONNECTIVITY,
    entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
).extend({cv.GenerateID(CONF_DMX512_RX_ID): cv.use_id(DMX512RX)})


async def to_code(config):
    hub = await cg.get_variable(config[CONF_DMX512_RX_ID])
    var = await binary_sensor.new_binary_sensor(config)
    cg.add(hub.set_signal_binary_sensor(var))
