"""ESPHome code generation for Fumis-based Palazzetti stoves."""

from __future__ import annotations

import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import time, uart
from esphome.const import CONF_ID, CONF_UPDATE_INTERVAL
from esphome.types import ConfigType

CODEOWNERS = ["@TheBarnHome"]
DEPENDENCIES = ["uart"]
AUTO_LOAD = ["binary_sensor", "button", "climate", "number", "sensor", "text_sensor", "time"]
MULTI_CONF = True
DOMAIN = "palazzetti"

CONF_CONTROL_ENABLED = "control_enabled"
CONF_TIME_ID = "time_id"

palazzetti_ns = cg.esphome_ns.namespace(DOMAIN)
PalazzettiComponent = palazzetti_ns.class_("PalazzettiComponent", cg.PollingComponent, uart.UARTDevice)

CONFIG_SCHEMA = cv.All(
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(PalazzettiComponent),
            cv.Optional(CONF_UPDATE_INTERVAL, default="15s"): cv.positive_time_period_seconds,
            cv.Optional(CONF_CONTROL_ENABLED, default=False): cv.boolean,
            cv.Optional(CONF_TIME_ID): cv.use_id(time.RealTimeClock),
        }
    )
    .extend(cv.polling_component_schema("15s"))
    .extend(uart.UART_DEVICE_SCHEMA),
)

# Use the explicit arguments supported by ESPHome releases before and after
# uart.Framing was added; the required wire format remains 38400 8N1.
FINAL_VALIDATE_SCHEMA = uart.final_validate_device_schema(
    "palazzetti",
    baud_rate=38400,
    require_tx=True,
    require_rx=True,
    data_bits=8,
    parity="NONE",
    stop_bits=1,
)


async def to_code(config: ConfigType) -> None:
    """Create the hub and retain a strict UART configuration contract."""
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await uart.register_uart_device(var, config)
    cg.add(var.set_control_enabled(config[CONF_CONTROL_ENABLED]))
    if time_id := config.get(CONF_TIME_ID):
        clock = await cg.get_variable(time_id)
        cg.add(var.set_time(clock))
