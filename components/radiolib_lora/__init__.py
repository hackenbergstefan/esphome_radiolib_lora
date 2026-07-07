from typing import Any

import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.core import ID
from esphome import pins, automation
from esphome.const import CONF_ID, CONF_DATA, CONF_TRIGGER_ID, CONF_SPI_ID
from esphome.components import spi

DEPENDENCIES = ["spi"]

radiolib_ns = cg.esphome_ns.namespace("radiolib_lora")
RadioLibLora = radiolib_ns.class_("RadioLibLora", cg.Component)

SendPacketAction = radiolib_ns.class_(
    "SendPacketAction",
    automation.Action,
)
PacketReceivedTrigger = radiolib_ns.class_(
    "PacketReceivedTrigger",
    automation.Trigger.template(cg.std_string),
)

CONF_CS_PIN = "cs_pin"
CONF_DIO1_PIN = "dio1_pin"
CONF_RST_PIN = "rst_pin"
CONF_BUSY_PIN = "busy_pin"
CONF_FREQUENCY = "frequency"
CONF_MESSAGE = "message"
CONF_SEND_INTERVAL = "send_interval"
CONF_ON_PACKET = "on_packet"
CONF_MODE = "mode"

RadioMode = radiolib_ns.enum("RadioMode")
RADIO_MODES = {
    "receiver": RadioMode.RECEIVER,
    "transmitter": RadioMode.TRANSMITTER,
}

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(RadioLibLora),
        cv.Required(CONF_CS_PIN): pins.internal_gpio_output_pin_number,
        cv.Required(CONF_DIO1_PIN): pins.internal_gpio_input_pin_number,
        cv.Required(CONF_RST_PIN): pins.internal_gpio_output_pin_number,
        cv.Required(CONF_BUSY_PIN): pins.internal_gpio_input_pin_number,
        cv.Optional(CONF_ON_PACKET): automation.validate_automation(
            {
                cv.GenerateID(CONF_TRIGGER_ID): cv.declare_id(PacketReceivedTrigger),
            }
        ),
        cv.Required(CONF_MODE): cv.enum(
            RADIO_MODES,
            lower=True,
        ),
    }
).extend(cv.COMPONENT_SCHEMA)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)

    cg.add(var.set_cs_pin(config[CONF_CS_PIN]))
    cg.add(var.set_dio1_pin(config[CONF_DIO1_PIN]))
    cg.add(var.set_rst_pin(config[CONF_RST_PIN]))
    cg.add(var.set_busy_pin(config[CONF_BUSY_PIN]))

    cg.add(var.set_mode(config[CONF_MODE]))
    for conf in config.get(CONF_ON_PACKET, []):
        trigger = cg.new_Pvariable(conf[CONF_TRIGGER_ID], var)
        cg.add(var.add_on_packet_callback(trigger))
        await automation.build_automation(trigger, [(cg.std_string, "x")], conf)

    cg.add_library("jgromes/RadioLib", "^7.7.1")


@automation.register_action(
    "radiolib_lora.send_packet",
    SendPacketAction,
    cv.Schema(
        {
            cv.GenerateID(): cv.use_id(RadioLibLora),
            cv.Required(CONF_DATA): cv.templatable(cv.string),
        }
    ),
    synchronous=True,
)
async def send_packet_action_to_code(config, action_id, template_arg, args):
    parent = await cg.get_variable(config[CONF_ID])

    var = cg.new_Pvariable(action_id, template_arg, parent)

    template_ = await cg.templatable(
        config[CONF_DATA],
        args,
        cg.std_string,
    )

    cg.add(var.set_data(template_))

    return var
