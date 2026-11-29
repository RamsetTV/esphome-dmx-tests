import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import sensor
from esphome.const import (
    CONF_CHANNEL,
    CONF_TYPE,
    ENTITY_CATEGORY_DIAGNOSTIC,
    STATE_CLASS_MEASUREMENT,
    UNIT_HERTZ,
)

from . import CONF_DMX512_RX_ID, DMX512RX

DEPENDENCIES = ["dmx512_rx"]

TYPE_CHANNEL = "channel"
TYPE_FRAME_RATE = "frame_rate"
TYPE_SLOTS = "slots"

HUB = {cv.GenerateID(CONF_DMX512_RX_ID): cv.use_id(DMX512RX)}

CONFIG_SCHEMA = cv.typed_schema(
    {
        # value of one slot, 0..255
        TYPE_CHANNEL: sensor.sensor_schema(
            accuracy_decimals=0,
            state_class=STATE_CLASS_MEASUREMENT,
            icon="mdi:tune-vertical",
        )
        .extend(HUB)
        .extend({cv.Required(CONF_CHANNEL): cv.int_range(min=1, max=512)}),
        # received frames per second
        TYPE_FRAME_RATE: sensor.sensor_schema(
            unit_of_measurement=UNIT_HERTZ,
            accuracy_decimals=1,
            state_class=STATE_CLASS_MEASUREMENT,
            entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
        ).extend(HUB),
        # number of slots in the last frame
        TYPE_SLOTS: sensor.sensor_schema(
            accuracy_decimals=0,
            entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
        ).extend(HUB),
    },
    default_type=TYPE_CHANNEL,
    lower=True,
)


async def to_code(config):
    hub = await cg.get_variable(config[CONF_DMX512_RX_ID])
    var = await sensor.new_sensor(config)
    if config[CONF_TYPE] == TYPE_CHANNEL:
        cg.add(hub.add_channel_sensor(config[CONF_CHANNEL], var))
    elif config[CONF_TYPE] == TYPE_FRAME_RATE:
        cg.add(hub.set_frame_rate_sensor(var))
    else:
        cg.add(hub.set_slots_sensor(var))
