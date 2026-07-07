#include "radiolib_lora.h"
#include "esphome/core/log.h"

namespace esphome {
namespace radiolib_lora {

static const char *const TAG = "radiolib_lora";

volatile bool receivedFlag = false;

#if defined(ESP8266) || defined(ESP32)
ICACHE_RAM_ATTR
#endif
void setFlag(void) {
  // we got a packet, set the flag
  receivedFlag = true;
}

RadioLibLora::RadioLibLora() = default;
RadioLibLora::~RadioLibLora() {
  if (radio_ != nullptr) {
    delete radio_;
    radio_ = nullptr;
  }
  if (module_ != nullptr) {
    delete module_;
    module_ = nullptr;
  }
}

void RadioLibLora::setup() {
  module_ = new Module(cs_pin_, dio1_pin_, rst_pin_, busy_pin_);
  radio_ = new SX1262(module_);

  ConfigLoRa_t config;
  config.frequency = 868;
  int state = radio_->begin(config);
  if (state != RADIOLIB_ERR_NONE) {
    ESP_LOGE(TAG, "Radio init failed, code %d", state);
    mark_failed();
    return;
  }

  if (mode_ == RadioMode::RECEIVER) {
    radio_->setPacketReceivedAction(setFlag);
    radio_->startReceive();
  }
  ESP_LOGI(TAG, "Radio initialized");
}

void RadioLibLora::send_packet(const std::string &msg) {
  ESP_LOGI("radiolib", "Sending: %s", msg.c_str());

  int state = radio_->transmit(msg.c_str());

  if (state == RADIOLIB_ERR_NONE) {
    ESP_LOGI("radiolib", "TX success");
  } else {
    ESP_LOGE("radiolib", "TX failed: %d", state);
  }
}

void RadioLibLora::loop() {
  if (!receivedFlag)
    return;

  receivedFlag = false;

  String payload;
  int state = radio_->readData(payload);

  if (state == RADIOLIB_ERR_NONE) {
    ESP_LOGV("radiolib", "Received packet!");
    ESP_LOGV("[SX1262] Data:\t\t%s", payload.c_str());

    ESP_LOGV("radiolib", "RSSI:\t\t%f dBm", radio_->getRSSI());
    ESP_LOGV("radiolib", "SNR:\t\t%f dB", radio_->getSNR());
    ESP_LOGV("radiolib", "Frequency error:\t%f Hz",
             radio_->getFrequencyError());

    for (auto *trigger : packet_triggers_) {
      trigger->trigger(payload.c_str());
    }
  } else {
    ESP_LOGE("radiolib", "RX failed: %d", state);
  }
}

} // namespace radiolib_lora
} // namespace esphome
