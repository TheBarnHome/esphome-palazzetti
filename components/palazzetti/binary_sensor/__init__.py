"""Diagnostic binary sensors for the Palazzetti hub."""

from __future__ import annotations

import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import binary_sensor
from esphome.const import CONF_ID
from esphome.types import ConfigType

from .. import DOMAIN, PalazzettiComponent

DEPENDENCIES = [DOMAIN]
CONF_PALAZZETTI_ID = "palazzetti_id"
CONF_CONNECTED = "connected"
CONF_DATA_FRESH = "data_fresh"

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(CONF_PALAZZETTI_ID): cv.use_id(PalazzettiComponent),
        cv.Optional(CONF_CONNECTED): binary_sensor.binary_sensor_schema(
            device_class="connectivity", entity_category="diagnostic"
        ),
        cv.Optional(CONF_DATA_FRESH): binary_sensor.binary_sensor_schema(entity_category="diagnostic"),
    }
)


async def to_code(config: ConfigType) -> None:
    parent = await cg.get_variable(config[CONF_PALAZZETTI_ID])
    if connected := config.get(CONF_CONNECTED):
        entity = await binary_sensor.new_binary_sensor(connected)
        cg.add(parent.set_connected_binary_sensor(entity))
    if data_fresh := config.get(CONF_DATA_FRESH):
        entity = await binary_sensor.new_binary_sensor(data_fresh)
        cg.add(parent.set_data_fresh_binary_sensor(entity))
