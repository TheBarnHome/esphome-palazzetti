"""Authenticated local control dashboard for the Palazzetti hub."""

from __future__ import annotations

import esphome.codegen as cg
import esphome.config_validation as cv
from esphome import final_validate as fv
from esphome.components import web_server_base
from esphome.components.web_server import CONF_AUTH, CONF_WEB_SERVER
from esphome.components.web_server_base import CONF_WEB_SERVER_BASE_ID
from esphome.const import CONF_ID
from esphome.types import ConfigType

from esphome.components import palazzetti

AUTO_LOAD = ["web_server_base"]
DEPENDENCIES = ["palazzetti"]
DOMAIN = "palazzetti_web"

CONF_PALAZZETTI_ID = "palazzetti_id"
CONF_LANGUAGE = "language"

palazzetti_web_ns = cg.esphome_ns.namespace(DOMAIN)
PalazzettiWeb = palazzetti_web_ns.class_("PalazzettiWeb", cg.Component)

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(PalazzettiWeb),
        cv.GenerateID(CONF_PALAZZETTI_ID): cv.use_id(palazzetti.PalazzettiComponent),
        cv.GenerateID(CONF_WEB_SERVER_BASE_ID): cv.use_id(web_server_base.WebServerBase),
        cv.Optional(CONF_LANGUAGE, default="fr"): cv.one_of("fr", lower=True),
    }
).extend(cv.COMPONENT_SCHEMA)


def _require_authenticated_web_server(config: ConfigType) -> ConfigType:
    """Reject configurations that would expose dashboard controls without web authentication."""
    web_server_config = fv.full_config.get().get(CONF_WEB_SERVER, {})
    if not web_server_config.get(CONF_AUTH):
        raise cv.Invalid("palazzetti_web requires web_server.auth for all dashboard routes")
    return config


FINAL_VALIDATE_SCHEMA = _require_authenticated_web_server


async def to_code(config: ConfigType) -> None:
    parent = await cg.get_variable(config[CONF_PALAZZETTI_ID])
    base = await cg.get_variable(config[CONF_WEB_SERVER_BASE_ID])
    var = cg.new_Pvariable(config[CONF_ID], parent, base)
    await cg.register_component(var, config)
    cg.add(var.set_french(config[CONF_LANGUAGE] == "fr"))
