"""Numeric telemetry and diagnostics for the Palazzetti hub."""

from __future__ import annotations

import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import sensor
from esphome.const import CONF_ID
from esphome.types import ConfigType

from .. import DOMAIN, PalazzettiComponent

DEPENDENCIES = [DOMAIN]
CONF_PALAZZETTI_ID = "palazzetti_id"
CONF_COMMUNICATION_ERRORS = "communication_errors"
CONF_POWER = "power"
CONF_FAN_1_VALUE = "fan_1_value"
CONF_FAN_2_VALUE = "fan_2_value"
CONF_FAN_1_RPM = "fan_1_rpm"
CONF_DPRESS_TARGET = "dpress_target"
CONF_DPRESS_ACTUAL = "dpress_actual"
CONF_PELLET_QUANTITY_USED = "pellet_quantity_used_raw"
CONF_SETPOINT_CANDIDATE_1C33 = "setpoint_candidate_1c33_raw"
CONF_SETPOINT_CANDIDATE_1C54 = "setpoint_candidate_1c54_raw"
CONF_UI_CONFIG = "ui_config_raw"
CONF_ROOM_FAN_CANDIDATE = "room_fan_candidate_raw"
CONF_CHRONO_STATUS_RAW = "chrono_status_raw"
CONF_AUX_COUNTERS = ("raw_counter_2066", "raw_counter_206e", "raw_counter_2076", "raw_counter_2082", "raw_io_203c")
TEMPERATURE_KEYS = tuple(f"temperature_{index}" for index in range(1, 6))

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(CONF_PALAZZETTI_ID): cv.use_id(PalazzettiComponent),
        cv.Optional(CONF_COMMUNICATION_ERRORS): sensor.sensor_schema(
            accuracy_decimals=0, entity_category="diagnostic", icon="mdi:alert-circle-outline"
        ),
        cv.Optional(CONF_POWER): sensor.sensor_schema(accuracy_decimals=0),
        cv.Optional(CONF_FAN_1_VALUE): sensor.sensor_schema(
            accuracy_decimals=0, entity_category="diagnostic", icon="mdi:fan"
        ),
        cv.Optional(CONF_FAN_2_VALUE): sensor.sensor_schema(
            accuracy_decimals=0, entity_category="diagnostic", icon="mdi:fan"
        ),
        cv.Optional(CONF_FAN_1_RPM): sensor.sensor_schema(
            unit_of_measurement="rpm", accuracy_decimals=0, entity_category="diagnostic", icon="mdi:fan"
        ),
        cv.Optional(CONF_DPRESS_TARGET): sensor.sensor_schema(accuracy_decimals=0, entity_category="diagnostic"),
        cv.Optional(CONF_DPRESS_ACTUAL): sensor.sensor_schema(accuracy_decimals=0, entity_category="diagnostic"),
        cv.Optional(CONF_PELLET_QUANTITY_USED): sensor.sensor_schema(
            unit_of_measurement="kg",
            device_class="weight",
            state_class="total_increasing",
            accuracy_decimals=0,
            icon="mdi:counter",
        ),
        cv.Optional(CONF_SETPOINT_CANDIDATE_1C33): sensor.sensor_schema(accuracy_decimals=0, entity_category="diagnostic"),
        cv.Optional(CONF_SETPOINT_CANDIDATE_1C54): sensor.sensor_schema(accuracy_decimals=0, entity_category="diagnostic"),
        cv.Optional(CONF_UI_CONFIG): sensor.sensor_schema(accuracy_decimals=0, entity_category="diagnostic"),
        cv.Optional(CONF_ROOM_FAN_CANDIDATE): sensor.sensor_schema(accuracy_decimals=0, entity_category="diagnostic"),
        cv.Optional(CONF_CHRONO_STATUS_RAW): sensor.sensor_schema(accuracy_decimals=0, entity_category="diagnostic"),
        **{cv.Optional(key): sensor.sensor_schema(accuracy_decimals=0, entity_category="diagnostic") for key in CONF_AUX_COUNTERS},
        **{
            cv.Optional(key): sensor.sensor_schema(
                unit_of_measurement="°C",
                device_class="temperature",
                state_class="measurement",
                entity_category="diagnostic",
            )
            for key in TEMPERATURE_KEYS
        },
    }
)


async def to_code(config: ConfigType) -> None:
    parent = await cg.get_variable(config[CONF_PALAZZETTI_ID])
    if errors := config.get(CONF_COMMUNICATION_ERRORS):
        entity = await sensor.new_sensor(errors)
        cg.add(parent.set_communication_error_sensor(entity))
    if power := config.get(CONF_POWER):
        entity = await sensor.new_sensor(power)
        cg.add(parent.set_power_sensor(entity))
    if fan_1_value := config.get(CONF_FAN_1_VALUE):
        entity = await sensor.new_sensor(fan_1_value)
        cg.add(parent.set_fan_1_value_sensor(entity))
    if fan_2_value := config.get(CONF_FAN_2_VALUE):
        entity = await sensor.new_sensor(fan_2_value)
        cg.add(parent.set_fan_2_value_sensor(entity))
    if fan_1_rpm := config.get(CONF_FAN_1_RPM):
        entity = await sensor.new_sensor(fan_1_rpm)
        cg.add(parent.set_fan_1_rpm_sensor(entity))
    if dpress_target := config.get(CONF_DPRESS_TARGET):
        entity = await sensor.new_sensor(dpress_target)
        cg.add(parent.set_dpress_target_sensor(entity))
    if dpress_actual := config.get(CONF_DPRESS_ACTUAL):
        entity = await sensor.new_sensor(dpress_actual)
        cg.add(parent.set_dpress_actual_sensor(entity))
    if pellet_quantity_used_raw := config.get(CONF_PELLET_QUANTITY_USED):
        entity = await sensor.new_sensor(pellet_quantity_used_raw)
        cg.add(parent.set_pellet_quantity_used_raw_sensor(entity))
    if candidate := config.get(CONF_SETPOINT_CANDIDATE_1C33):
        entity = await sensor.new_sensor(candidate)
        cg.add(parent.set_setpoint_candidate_1c33_raw_sensor(entity))
    if candidate := config.get(CONF_SETPOINT_CANDIDATE_1C54):
        entity = await sensor.new_sensor(candidate)
        cg.add(parent.set_setpoint_candidate_1c54_raw_sensor(entity))
    if ui_config := config.get(CONF_UI_CONFIG):
        entity = await sensor.new_sensor(ui_config)
        cg.add(parent.set_ui_config_raw_sensor(entity))
    if candidate := config.get(CONF_ROOM_FAN_CANDIDATE):
        entity = await sensor.new_sensor(candidate)
        cg.add(parent.set_room_fan_candidate_raw_sensor(entity))
    if chrono_status := config.get(CONF_CHRONO_STATUS_RAW):
        entity = await sensor.new_sensor(chrono_status)
        cg.add(parent.set_chrono_status_raw_sensor(entity))
    for index, key in enumerate(CONF_AUX_COUNTERS):
        if aux := config.get(key):
            entity = await sensor.new_sensor(aux)
            cg.add(parent.set_aux_raw_sensor(index, entity))
    for index, key in enumerate(TEMPERATURE_KEYS):
        if temperature := config.get(key):
            entity = await sensor.new_sensor(temperature)
            cg.add(parent.set_temperature_sensor(index, entity))
