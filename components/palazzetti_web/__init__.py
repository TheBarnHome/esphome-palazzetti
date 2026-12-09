"""Local control dashboard for the Palazzetti hub."""

from __future__ import annotations

import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import web_server_base
from esphome.components.web_server_base import CONF_WEB_SERVER_BASE_ID
from esphome.const import CONF_ID
from esphome.types import ConfigType

from esphome.components import palazzetti

AUTO_LOAD = ["web_server_base"]
DEPENDENCIES = ["palazzetti"]
DOMAIN = "palazzetti_web"

CONF_PALAZZETTI_ID = "palazzetti_id"
CONF_LANGUAGE = "language"
CONF_SHOW_ROOM_FAN = "show_room_fan"

palazzetti_web_ns = cg.esphome_ns.namespace(DOMAIN)
PalazzettiWeb = palazzetti_web_ns.class_("PalazzettiWeb", cg.Component)

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(PalazzettiWeb),
        cv.GenerateID(CONF_PALAZZETTI_ID): cv.use_id(palazzetti.PalazzettiComponent),
        cv.GenerateID(CONF_WEB_SERVER_BASE_ID): cv.use_id(web_server_base.WebServerBase),
        cv.Optional(CONF_LANGUAGE, default="fr"): cv.one_of("fr", "en", lower=True),
        cv.Optional(CONF_SHOW_ROOM_FAN, default=False): cv.boolean,
    }
).extend(cv.COMPONENT_SCHEMA)


async def to_code(config: ConfigType) -> None:
    parent = await cg.get_variable(config[CONF_PALAZZETTI_ID])
    base = await cg.get_variable(config[CONF_WEB_SERVER_BASE_ID])
    var = cg.new_Pvariable(config[CONF_ID], parent, base)
    await cg.register_component(var, config)
    cg.add(var.set_french(config[CONF_LANGUAGE] == "fr"))
    cg.add(var.set_show_room_fan(config[CONF_SHOW_ROOM_FAN]))
