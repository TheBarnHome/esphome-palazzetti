"""Diagnostic text sensors for the Palazzetti hub."""

from __future__ import annotations

import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import text_sensor
from esphome.const import CONF_ID
from esphome.types import ConfigType

from .. import DOMAIN, PalazzettiComponent

DEPENDENCIES = [DOMAIN]
CONF_PALAZZETTI_ID = "palazzetti_id"
CONF_STATUS = "status"
CONF_STATUS_DETAIL = "status_detail"
CONF_IDENTITY = "identity"
CONF_DATE_TIME = "date_time"
CONF_LAST_COMMAND_RESULT = "last_command_result"

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(CONF_PALAZZETTI_ID): cv.use_id(PalazzettiComponent),
        cv.Optional(CONF_STATUS): text_sensor.text_sensor_schema(entity_category="diagnostic"),
        cv.Optional(CONF_STATUS_DETAIL): text_sensor.text_sensor_schema(entity_category="diagnostic"),
        cv.Optional(CONF_IDENTITY): text_sensor.text_sensor_schema(entity_category="diagnostic"),
        cv.Optional(CONF_DATE_TIME): text_sensor.text_sensor_schema(entity_category="diagnostic"),
        cv.Optional(CONF_LAST_COMMAND_RESULT): text_sensor.text_sensor_schema(entity_category="diagnostic"),
    }
)


async def to_code(config: ConfigType) -> None:
    parent = await cg.get_variable(config[CONF_PALAZZETTI_ID])
    if status := config.get(CONF_STATUS):
        entity = await text_sensor.new_text_sensor(status)
        cg.add(parent.set_status_text_sensor(entity))
    if status_detail := config.get(CONF_STATUS_DETAIL):
        entity = await text_sensor.new_text_sensor(status_detail)
        cg.add(parent.set_status_detail_text_sensor(entity))
    if identity := config.get(CONF_IDENTITY):
        entity = await text_sensor.new_text_sensor(identity)
        cg.add(parent.set_identity_text_sensor(entity))
    if date_time := config.get(CONF_DATE_TIME):
        entity = await text_sensor.new_text_sensor(date_time)
        cg.add(parent.set_date_time_text_sensor(entity))
    if result := config.get(CONF_LAST_COMMAND_RESULT):
        entity = await text_sensor.new_text_sensor(result)
        cg.add(parent.set_command_result_text_sensor(entity))
