#pragma once

#include "esphome/core/component.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/components/text_sensor/text_sensor.h"
#include "esphome/core/automation.h"
#include "esphome/core/gpio.h"          // Necesario para InternalGPIOPin
#include <SPI.h>
#include <LoRa.h>
#include <ArduinoJson.h>

namespace esphome {
namespace lora_receiver {

class LoRaReceiver : public Component {
 public:
  void set_cs_pin(InternalGPIOPin *pin) { cs_pin_ = pin; }
  void set_rst_pin(InternalGPIOPin *pin) { rst_pin_ = pin; }
  void set_dio0_pin(InternalGPIOPin *pin) { dio0_pin_ = pin; }
  void set_frequency(uint32_t frequency) { frequency_ = frequency; }
  
  void set_rssi_sensor(sensor::Sensor *sensor) { rssi_sensor_ = sensor; }
  void set_snr_sensor(sensor::Sensor *sensor) { snr_sensor_ = sensor; }
  void set_packet_count_sensor(sensor::Sensor *sensor) { packet_count_sensor_ = sensor; }
  void set_message_sensor(text_sensor::TextSensor *sensor) { message_sensor_ = sensor; }
  
  void set_temp_sensor(sensor::Sensor *sensor) { temp_sensor_ = sensor; }
  void set_press_sensor(sensor::Sensor *sensor) { press_sensor_ = sensor; }

  void setup() override;
  void loop() override;
  void send_message(const std::string &message);
  void reset_counter() { packet_count_ = 0; }

  sensor::Sensor *get_packet_count_sensor() { return packet_count_sensor_; }

 protected:
  InternalGPIOPin *cs_pin_;     // <-- CORRECTO
  InternalGPIOPin *rst_pin_;    // <-- CORRECTO
  InternalGPIOPin *dio0_pin_;   // <-- CORRECTO
  uint32_t frequency_;
  
  sensor::Sensor *rssi_sensor_{nullptr};
  sensor::Sensor *snr_sensor_{nullptr};
  sensor::Sensor *packet_count_sensor_{nullptr};
  text_sensor::TextSensor *message_sensor_{nullptr};
  
  sensor::Sensor *temp_sensor_{nullptr};
  sensor::Sensor *press_sensor_{nullptr};
  
  int packet_count_ = 0;
  bool initialized_ = false;
};

// Acciones
template<typename... Ts>
class SendMessageAction : public Action<Ts...> {
 public:
  SendMessageAction(LoRaReceiver *parent) : parent_(parent) {}
  TEMPLATABLE_VALUE(std::string, message)
  
  void play(const Ts &...x) override {
    this->parent_->send_message(this->message_.value(x...));
  }
  
 protected:
  LoRaReceiver *parent_;
};

template<typename... Ts>
class ResetCounterAction : public Action<Ts...> {
 public:
  ResetCounterAction(LoRaReceiver *parent) : parent_(parent) {}
  
  void play(const Ts &...x) override {
    this->parent_->reset_counter();
    if (this->parent_->get_packet_count_sensor() != nullptr) {
      this->parent_->get_packet_count_sensor()->publish_state(0);
    }
  }
  
 protected:
  LoRaReceiver *parent_;
};


}  // namespace lora_receiver
}  // namespace esphome
