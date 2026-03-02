#include "lora_receiver.h"
#include "esphome/core/log.h"
#include "esphome/core/gpio.h"


namespace esphome {
namespace lora_receiver {

static const char *const TAG = "lora_receiver";

void LoRaReceiver::setup() {
  ESP_LOGI(TAG, "Iniciando LoRa Receiver...");
  
  cs_pin_->setup();
  rst_pin_->setup();
  dio0_pin_->setup();
  
  rst_pin_->digital_write(false);
  delay(10);
  rst_pin_->digital_write(true);
  delay(10);
  
  LoRa.setPins(cs_pin_->get_pin(), rst_pin_->get_pin(), dio0_pin_->get_pin());
  
  if (!LoRa.begin(frequency_)) {
    ESP_LOGE(TAG, "¡Error al iniciar LoRa! Verifica conexiones.");
    return;
  }
  
  LoRa.setSpreadingFactor(7);
  LoRa.setSignalBandwidth(125E3);
  LoRa.setCodingRate4(5);
  LoRa.setPreambleLength(8);
  LoRa.setSyncWord(0x12);
  LoRa.enableCrc();
  
  initialized_ = true;
  ESP_LOGI(TAG, "LoRa iniciado en %u Hz", frequency_);
}

void LoRaReceiver::loop() {
  if (!initialized_) return;
  
  while (LoRa.available()) LoRa.read();

  int packetSize = LoRa.parsePacket();
  if (packetSize) {
    std::string received = "";
    while (LoRa.available()) {
      received += (char)LoRa.read();
    }
    
    int rssi = LoRa.packetRssi();
    float snr = LoRa.packetSnr();
    packet_count_++;
    
    ESP_LOGI(TAG, "RX: %s | RSSI: %d | SNR: %.1f", 
             received.c_str(), rssi, snr);
    
    // Publicar valores básicos
    if (rssi_sensor_ != nullptr) rssi_sensor_->publish_state(rssi);
    if (snr_sensor_ != nullptr) snr_sensor_->publish_state(snr);
    if (packet_count_sensor_ != nullptr) packet_count_sensor_->publish_state(packet_count_);
    if (message_sensor_ != nullptr) message_sensor_->publish_state(received);
    
    // Parsear JSON si es del LORA2
    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, received.c_str());
    
    if (!error) {
      const char* id = doc["id"];
      if (id && strcmp(id, "LORA2") == 0) {
        float temp = doc["t"];
        float press = doc["p"];
        
        ESP_LOGI(TAG, "Datos LORA2: Temp=%.1f°C, Pres=%.1fhPa", temp, press);
        
        if (temp_sensor_ != nullptr && !isnan(temp)) 
          temp_sensor_->publish_state(temp);
        if (press_sensor_ != nullptr && !isnan(press)) 
          press_sensor_->publish_state(press);
      }
    }
  }
}

void LoRaReceiver::send_message(const std::string &message) {
  if (!initialized_) {
    ESP_LOGW(TAG, "No se puede enviar, LoRa no inicializado");
    return;
  }
  
  LoRa.beginPacket();
  LoRa.print(message.c_str());
  LoRa.endPacket();
  ESP_LOGI(TAG, "TX: %s", message.c_str());
}

}  // namespace lora_receiver
}  // namespace esphome