import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import sensor, text_sensor
from esphome.const import (
    CONF_ID,
    CONF_CS_PIN,
    CONF_RESET_PIN,
    UNIT_DECIBEL,
    UNIT_DECIBEL_MILLIWATT,
    DEVICE_CLASS_SIGNAL_STRENGTH,
    STATE_CLASS_TOTAL_INCREASING,
    UNIT_CELSIUS,
    UNIT_HECTOPASCAL,
)
from esphome import pins
from esphome.core import coroutine
from esphome.automation import maybe_simple_id

CONF_LORA_RECEIVER = "lora_receiver"
CONF_DIO0_PIN = "dio0_pin"
CONF_FREQUENCY = "frequency"
CONF_RSSI_SENSOR = "rssi_sensor"
CONF_SNR_SENSOR = "snr_sensor"
CONF_PACKET_COUNT_SENSOR = "packet_count_sensor"
CONF_MESSAGE_TEXT_SENSOR = "message_text_sensor"
CONF_TEMP_SENSOR = "temp_sensor"
CONF_PRESS_SENSOR = "press_sensor"

lora_receiver_ns = cg.esphome_ns.namespace("lora_receiver")
LoRaReceiver = lora_receiver_ns.class_("LoRaReceiver", cg.Component)

SendMessageAction = lora_receiver_ns.class_("SendMessageAction", cg.Component)
ResetCounterAction = lora_receiver_ns.class_("ResetCounterAction", cg.Component)

CONFIG_SCHEMA = cv.Schema({
    cv.GenerateID(): cv.declare_id(LoRaReceiver),
    cv.Required(CONF_CS_PIN): pins.gpio_output_pin_schema,
    cv.Required(CONF_RESET_PIN): pins.gpio_output_pin_schema,
    cv.Required(CONF_DIO0_PIN): pins.gpio_input_pin_schema,
    cv.Required(CONF_FREQUENCY): cv.int_,
    cv.Optional(CONF_RSSI_SENSOR): sensor.sensor_schema(
        unit_of_measurement=UNIT_DECIBEL_MILLIWATT,
        device_class=DEVICE_CLASS_SIGNAL_STRENGTH,
        accuracy_decimals=0,
    ),
    cv.Optional(CONF_SNR_SENSOR): sensor.sensor_schema(
        unit_of_measurement=UNIT_DECIBEL,
        accuracy_decimals=1,
    ),
    cv.Optional(CONF_PACKET_COUNT_SENSOR): sensor.sensor_schema(
        state_class=STATE_CLASS_TOTAL_INCREASING,
        accuracy_decimals=0,
    ),
    cv.Optional(CONF_MESSAGE_TEXT_SENSOR): text_sensor.text_sensor_schema(),
    cv.Optional(CONF_TEMP_SENSOR): sensor.sensor_schema(
        unit_of_measurement=UNIT_CELSIUS,
        accuracy_decimals=1,
    ),
    cv.Optional(CONF_PRESS_SENSOR): sensor.sensor_schema(
        unit_of_measurement=UNIT_HECTOPASCAL,
        accuracy_decimals=1,
    ),
}).extend(cv.COMPONENT_SCHEMA)

async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    
    cs = await cg.gpio_pin_expression(config[CONF_CS_PIN])
    cg.add(var.set_cs_pin(cs))
    
    rst = await cg.gpio_pin_expression(config[CONF_RESET_PIN])
    cg.add(var.set_rst_pin(rst))
    
    dio0 = await cg.gpio_pin_expression(config[CONF_DIO0_PIN])
    cg.add(var.set_dio0_pin(dio0))
    
    cg.add(var.set_frequency(config[CONF_FREQUENCY]))
    
    if CONF_RSSI_SENSOR in config:
        sens = await sensor.new_sensor(config[CONF_RSSI_SENSOR])
        cg.add(var.set_rssi_sensor(sens))
    
    if CONF_SNR_SENSOR in config:
        sens = await sensor.new_sensor(config[CONF_SNR_SENSOR])
        cg.add(var.set_snr_sensor(sens))
    
    if CONF_PACKET_COUNT_SENSOR in config:
        sens = await sensor.new_sensor(config[CONF_PACKET_COUNT_SENSOR])
        cg.add(var.set_packet_count_sensor(sens))
    
    if CONF_MESSAGE_TEXT_SENSOR in config:
        sens = await text_sensor.new_text_sensor(config[CONF_MESSAGE_TEXT_SENSOR])
        cg.add(var.set_message_sensor(sens))
    
    if CONF_TEMP_SENSOR in config:
        sens = await sensor.new_sensor(config[CONF_TEMP_SENSOR])
        cg.add(var.set_temp_sensor(sens))
    
    if CONF_PRESS_SENSOR in config:
        sens = await sensor.new_sensor(config[CONF_PRESS_SENSOR])
        cg.add(var.set_press_sensor(sens))
    
    cg.add_library("LoRa", None)
    cg.add_library("ArduinoJson", None)

LORA_SEND_MESSAGE_SCHEMA = cv.Schema({
    cv.GenerateID(): cv.use_id(LoRaReceiver),
    cv.Required("message"): cv.templatable(cv.string),
})

@coroutine
async def lora_send_message_to_code(config, action_id, template_arg, args):
    paren = await cg.get_variable(config[CONF_ID])
    var = cg.new_Pvariable(action_id, template_arg, paren)
    template_ = await cg.templatable(config["message"], args, cg.std_string)
    cg.add(var.set_message(template_))
    return var

from esphome import automation
automation.register_action(
    "lora_receiver.send_message",
    SendMessageAction,
    LORA_SEND_MESSAGE_SCHEMA,
)(lora_send_message_to_code)

LORA_RESET_COUNTER_SCHEMA = cv.Schema({
    cv.GenerateID(): cv.use_id(LoRaReceiver),
})

@coroutine
async def lora_reset_counter_to_code(config, action_id, template_arg, args):
    paren = await cg.get_variable(config[CONF_ID])
    var = cg.new_Pvariable(action_id, template_arg, paren)
    return var

automation.register_action(
    "lora_receiver.reset_counter",
    ResetCounterAction,
    LORA_RESET_COUNTER_SCHEMA,
)(lora_reset_counter_to_code)