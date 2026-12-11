import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import climate
from esphome.const import CONF_ID
from .. import DOMAIN, PalazzettiComponent

CONF_PALAZZETTI_ID = "palazzetti_id"

DEPENDENCIES = ["palazzetti"]

PalazzettiClimate = cg.esphome_ns.namespace("palazzetti").class_("PalazzettiClimate", climate.Climate, cg.Parented.template(PalazzettiComponent))

CONFIG_SCHEMA = climate.climate_schema(PalazzettiClimate).extend({
    cv.GenerateID(CONF_PALAZZETTI_ID): cv.use_id(PalazzettiComponent),
})

async def to_code(config):
    cg.add_define("USE_PALAZZETTI_CLIMATE")
    parent = await cg.get_variable(config[CONF_PALAZZETTI_ID])
    var = cg.new_Pvariable(config[CONF_ID], parent)
    await climate.register_climate(var, config)
    cg.add(parent.set_climate(var))
