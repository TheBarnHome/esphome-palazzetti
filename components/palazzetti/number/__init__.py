"""Gated native control entities for Palazzetti."""

from __future__ import annotations

import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import number
from esphome.const import CONF_ID
from esphome.types import ConfigType

from .. import DOMAIN, PalazzettiComponent

DEPENDENCIES = [DOMAIN]
CONF_PALAZZETTI_ID = "palazzetti_id"
CONF_POWER_CONTROL = "power_control"
CONF_SETPOINT_CONTROL = "setpoint_control"
CONF_ROOM_FAN_CONTROL = "room_fan_control"

palazzetti_ns = cg.esphome_ns.namespace(DOMAIN)
PowerControlNumber = palazzetti_ns.class_("PowerControlNumber", number.Number, cg.Parented.template(PalazzettiComponent))
SetpointControlNumber = palazzetti_ns.class_("SetpointControlNumber", number.Number, cg.Parented.template(PalazzettiComponent))
RoomFanControlNumber = palazzetti_ns.class_("RoomFanControlNumber", number.Number, cg.Parented.template(PalazzettiComponent))

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(CONF_PALAZZETTI_ID): cv.use_id(PalazzettiComponent),
        cv.Optional(CONF_POWER_CONTROL): number.number_schema(PowerControlNumber),
        cv.Optional(CONF_SETPOINT_CONTROL): number.number_schema(SetpointControlNumber),
        cv.Optional(CONF_ROOM_FAN_CONTROL): number.number_schema(RoomFanControlNumber),
    }
)


async def to_code(config: ConfigType) -> None:
    parent = await cg.get_variable(config[CONF_PALAZZETTI_ID])
    if power_control := config.get(CONF_POWER_CONTROL):
        entity = await number.new_number(power_control, min_value=1, max_value=5, step=1)
        cg.add(entity.set_parent(parent))
        cg.add(parent.set_power_control_number(entity))
    if setpoint_control := config.get(CONF_SETPOINT_CONTROL):
        entity = await number.new_number(setpoint_control, min_value=30, max_value=80, step=1)
        cg.add(entity.set_parent(parent))
        cg.add(parent.set_setpoint_control_number(entity))
    if room_fan_control := config.get(CONF_ROOM_FAN_CONTROL):
        entity = await number.new_number(room_fan_control, min_value=0, max_value=7, step=1)
        cg.add(entity.set_parent(parent))
        cg.add(parent.set_room_fan_control_number(entity))
