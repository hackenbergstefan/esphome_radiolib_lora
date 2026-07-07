# Custom component for ESPHome

## Example

```yml
esphome:
  name: lora_sender

  libraries:
    - SPI

esp32:
  board: esp32-c3-devkitm-1
  framework:
    type: arduino

logger:
  level: VERBOSE

external_components:
  - source: github://hackenbergstefan/esphome_radiolib_lora@main
    components: [radiolib_lora]

spi:
  clk_pin: GPIO4
  miso_pin: GPIO5
  mosi_pin: GPIO6

radiolib_lora:
  id: lora
  mode: transmitter
  cs_pin: GPIO10
  dio1_pin: GPIO0
  rst_pin: GPIO1
  busy_pin: GPIO3

interval:
  - interval: 30s
    then:
      - radiolib_lora.send_packet:
          data: "Hello World"
```
