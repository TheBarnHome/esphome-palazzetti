"""ESPHome code generation for Fumis-based Palazzetti stoves."""

from __future__ import annotations

import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import uart
from esphome.const import CONF_ID, CONF_UPDATE_INTERVAL
from esphome.types import ConfigType

CODEOWNERS = ["@TheBarnHome"]
DEPENDENCIES = ["uart"]
AUTO_LOAD = ["binary_sensor", "button", "number", "sensor", "text_sensor"]
MULTI_CONF = True
DOMAIN = "palazzetti"

CONF_CONTROL_ENABLED = "control_enabled"


def validate_control_enabled(value: bool) -> bool:
    """Reject a configuration that could imply unsupported appliance control."""
    if value:
        raise cv.Invalid(
            "palazzetti control_enabled is not available: no capability-gated, non-replaying command path exists"
        )
    return value


palazzetti_ns = cg.esphome_ns.namespace(DOMAIN)
PalazzettiComponent = palazzetti_ns.class_("PalazzettiComponent", cg.PollingComponent, uart.UARTDevice)

CONFIG_SCHEMA = cv.All(
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(PalazzettiComponent),
            cv.Optional(CONF_UPDATE_INTERVAL, default="15s"): cv.positive_time_period_seconds,
            cv.Optional(CONF_CONTROL_ENABLED, default=False): cv.All(cv.boolean, validate_control_enabled),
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
