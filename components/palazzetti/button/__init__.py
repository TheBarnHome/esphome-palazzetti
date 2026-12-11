"""Read-only diagnostic buttons for the Palazzetti hub."""

from __future__ import annotations

import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import button
from esphome.const import CONF_ID
from esphome.types import ConfigType

from .. import DOMAIN, PalazzettiComponent

DEPENDENCIES = [DOMAIN]
CONF_PALAZZETTI_ID = "palazzetti_id"
CONF_REFRESH_IDENTITY = "refresh_identity"
CONF_SYNC_CLOCK = "sync_clock"
CONF_START = "start"
CONF_STOP = "stop"

RefreshIdentityButton = cg.esphome_ns.namespace(DOMAIN).class_("RefreshIdentityButton", button.Button, cg.Parented.template(PalazzettiComponent))
ClockSyncButton = cg.esphome_ns.namespace(DOMAIN).class_("ClockSyncButton", button.Button, cg.Parented.template(PalazzettiComponent))
StartStopButton = cg.esphome_ns.namespace(DOMAIN).class_("StartStopButton", button.Button, cg.Parented.template(PalazzettiComponent))

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(CONF_PALAZZETTI_ID): cv.use_id(PalazzettiComponent),
        cv.Optional(CONF_REFRESH_IDENTITY): button.button_schema(
            RefreshIdentityButton, entity_category="diagnostic"
        ),
        cv.Optional(CONF_SYNC_CLOCK): button.button_schema(ClockSyncButton, entity_category="config"),
        cv.Optional(CONF_START): button.button_schema(StartStopButton, entity_category="config"),
        cv.Optional(CONF_STOP): button.button_schema(StartStopButton, entity_category="config"),
    }
)


async def to_code(config: ConfigType) -> None:
    parent = await cg.get_variable(config[CONF_PALAZZETTI_ID])
    if button_config := config.get(CONF_REFRESH_IDENTITY):
        entity = cg.new_Pvariable(button_config[CONF_ID], parent)
        await button.register_button(entity, button_config)
    if button_config := config.get(CONF_START):
        entity = cg.new_Pvariable(button_config[CONF_ID], parent, True)
        await button.register_button(entity, button_config)
    if button_config := config.get(CONF_STOP):
        entity = cg.new_Pvariable(button_config[CONF_ID], parent, False)
        await button.register_button(entity, button_config)
    if button_config := config.get(CONF_SYNC_CLOCK):
        entity = cg.new_Pvariable(button_config[CONF_ID], parent)
        await button.register_button(entity, button_config)
