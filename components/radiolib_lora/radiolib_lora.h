#pragma once

#include "esphome/components/spi/spi.h"
#include "esphome/core/automation.h"
#include "esphome/core/component.h"
#include <RadioLib.h>

namespace esphome {
namespace radiolib_lora {

enum RadioMode {
  RECEIVER,
  TRANSMITTER,
};

class RadioLibLora;
class PacketReceivedTrigger : public Trigger<std::string> {
public:
  explicit PacketReceivedTrigger(RadioLibLora *parent) {}
};

class RadioLibLora : public Component {
public:
  RadioLibLora();
  ~RadioLibLora();

  void setup() override;
  void loop() override;
  float get_setup_priority() const override {
    return setup_priority::AFTER_CONNECTION;
  }
  void set_mode(RadioMode mode) { mode_ = mode; }

  void set_cs_pin(uint8_t pin) { cs_pin_ = pin; }
  void set_dio1_pin(uint8_t pin) { dio1_pin_ = pin; }
  void set_rst_pin(uint8_t pin) { rst_pin_ = pin; }
  void set_busy_pin(uint8_t pin) { busy_pin_ = pin; }
  void send_packet(const std::string &msg);

  void add_on_packet_callback(PacketReceivedTrigger *trigger) {
    this->packet_triggers_.push_back(trigger);
  }

protected:
  RadioMode mode_{RadioMode::RECEIVER};
  uint32_t cs_pin_{10};
  uint32_t dio1_pin_{0};
  uint32_t rst_pin_{1};
  uint32_t busy_pin_{3};
  Module *module_{nullptr};
  SX1262 *radio_{nullptr};
  std::vector<PacketReceivedTrigger *> packet_triggers_;
};

template <typename... Ts> class SendPacketAction : public Action<Ts...> {
public:
  explicit SendPacketAction(RadioLibLora *parent) : parent_(parent) {}

  TEMPLATABLE_VALUE(std::string, data)

  void play(Ts... x) override { parent_->send_packet(this->data_.value(x...)); }

protected:
  RadioLibLora *parent_;
};

} // namespace radiolib_lora
} // namespace esphome
