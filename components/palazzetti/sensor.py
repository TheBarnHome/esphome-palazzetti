"""Diagnostic numeric sensors for the Palazzetti hub."""

from __future__ import annotations

import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import sensor
from esphome.const import CONF_ID
from esphome.types import ConfigType

from . import DOMAIN, PalazzettiComponent

DEPENDENCIES = [DOMAIN]
CONF_PALAZZETTI_ID = "palazzetti_id"
CONF_COMMUNICATION_ERRORS = "communication_errors"

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(CONF_PALAZZETTI_ID): cv.use_id(PalazzettiComponent),
        cv.Optional(CONF_COMMUNICATION_ERRORS): sensor.sensor_schema(
            accuracy_decimals=0, entity_category="diagnostic", icon="mdi:alert-circle-outline"
        ),
    }
)


async def to_code(config: ConfigType) -> None:
    parent = await cg.get_variable(config[CONF_PALAZZETTI_ID])
    if errors := config.get(CONF_COMMUNICATION_ERRORS):
        entity = await sensor.new_sensor(errors)
        cg.add(parent.set_communication_error_sensor(entity))
