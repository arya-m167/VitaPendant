/*
  Example ESP32 sketch (Arduino) that streams MPU6050 and MAX30102 samples
  over a BLE UART characteristic. This is a skeleton — adapt pins and libs.
*/

#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEServer.h>
#include <BLE2902.h>
#include <Wire.h>

// Replace with your sensor libraries and reading code
// Required libraries (install via Library Manager):
//  - MPU6050_light (or other MPU6050 library)
//  - SparkFun MAX3010x (MAX30105) or equivalent MAX30102 driver
//  - I2S (built into ESP32 core) for INMP441
// The code below is a best-effort integration example; adapt to your exact libraries.

#include <MPU6050_light.h>
#include <MAX30105.h>
#include "driver/i2s.h"

// Global sensor objects
MPU6050 mpu(Wire);
MAX30105 particleSensor;

BLEServer* pServer = nullptr;
BLECharacteristic* pTxCharacteristic = nullptr; // notify -> central
BLECharacteristic* pRxCharacteristic = nullptr; // write <- central

const int BUZZER_PIN = 2; // adapt to your board wiring

// UUIDs for a custom UART service/characteristic
BLEUUID serviceUUID("6E400001-B5A3-F393-E0A9-E50E24DCCA9E");
BLEUUID txCharUUID("6E400003-B5A3-F393-E0A9-E50E24DCCA9E");
BLEUUID rxCharUUID("6E400002-B5A3-F393-E0A9-E50E24DCCA9E");

class RxCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *pChar) {
    std::string val = pChar->getValue();
    if (val.size() > 0) {
      Serial.print("Received write: ");
      Serial.println(val.c_str());
      if (val == "ALERT") {
        // trigger buzzer pulse
        digitalWrite(BUZZER_PIN, HIGH);
        delay(800);
        digitalWrite(BUZZER_PIN, LOW);
      }
    }
  }
};

void setup() {
  Serial.begin(115200);
  Wire.begin();
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  BLEDevice::init("VitaPendant-ESP32");
  pServer = BLEDevice::createServer();
  BLEService *pService = pServer->createService(serviceUUID);

  pTxCharacteristic = pService->createCharacteristic(txCharUUID, BLECharacteristic::PROPERTY_NOTIFY);
  pTxCharacteristic->addDescriptor(new BLE2902());

  pRxCharacteristic = pService->createCharacteristic(rxCharUUID, BLECharacteristic::PROPERTY_WRITE);
  pRxCharacteristic->setCallbacks(new RxCallbacks());

  pService->start();
  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(serviceUUID);
  pAdvertising->start();

  // initialize sensors here
  // MPU6050 init
  Wire.begin();
  mpu.begin();
  mpu.calcGyroOffsets(true);

  // MAX30105 init
  if (!particleSensor.begin(Wire, I2C_SPEED_STANDARD)) {
    Serial.println("MAX30105 not found. Check wiring.");
  } else {
    particleSensor.setup();
  }

  // I2S init for INMP441 (default pins used by ESP32's I2S0)
  // Note: adapt pin numbers for your board if necessary
  i2s_config_t i2s_config = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
    .sample_rate = 16000,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
    .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
    .communication_format = I2S_COMM_FORMAT_I2S_MSB,
    .intr_alloc_flags = 0,
    .dma_buf_count = 2,
    .dma_buf_len = 1024,
    .use_apll = false
  };
  i2s_pin_config_t pin_config = {
    .bck_io_num = 26,
    .ws_io_num = 25,
    .data_out_num = I2S_PIN_NO_CHANGE,
    .data_in_num = 22
  };
  i2s_driver_install(I2S_NUM_0, &i2s_config, 0, NULL);
  i2s_set_pin(I2S_NUM_0, &pin_config);

}

void loop() {
  // Read MPU6050
  mpu.update();
  float ax = mpu.getAccX();
  float ay = mpu.getAccY();
  float az = mpu.getAccZ();

  // Read MAX30105 (raw IR value)
  uint32_t irValue = 0;
  if (particleSensor.safeCheck()) {
    irValue = particleSensor.getIR();
  }

  // Simple placeholder heart rate estimation (NOT production-grade)
  // Map IR value to a plausible HR range for demo purposes
  float heart_rate = 0.0;
  if (irValue > 50000) heart_rate = 80 + (irValue % 10);
  else if (irValue > 30000) heart_rate = 70 + (irValue % 10);
  else heart_rate = 60 + (irValue % 10);

  // Read a short audio buffer from I2S and compute RMS as an audio feature
  const int SAMPLES = 256;
  int16_t i2s_buffer[SAMPLES];
  size_t bytes_read = 0;
  i2s_read(I2S_NUM_0, (void*)i2s_buffer, SAMPLES * sizeof(int16_t), &bytes_read, portMAX_DELAY);
  float sumsq = 0.0;
  int samples_read = bytes_read / sizeof(int16_t);
  for (int i = 0; i < samples_read; ++i) {
    float v = (float)i2s_buffer[i];
    sumsq += v * v;
  }
  float rms = 0.0;
  if (samples_read > 0) rms = sqrt(sumsq / samples_read);

  // Build JSON payload
  String payload = "{";
  payload += "\"accel\": [{\"x\": " + String(ax, 3) + ", \"y\": " + String(ay, 3) + ", \"z\": " + String(az, 3) + "}],";
  payload += "\"heart_rate\": " + String(heart_rate, 1) + ",";
  payload += "\"audio_features\": [" + String(rms, 2) + "]";
  payload += "}";

  pTxCharacteristic->setValue((uint8_t*)payload.c_str(), payload.length());
  pTxCharacteristic->notify();
  delay(500);

void loop() {
  // read sensors, format as JSON
  float ax = random(-2000, 2000) / 1000.0; // placeholder
  float ay = random(-2000, 2000) / 1000.0;
  float az = random(-2000, 2000) / 1000.0;
  int hr = 60 + random(0, 40);

  String payload = "{";
  payload += "\"accel\": [{\"x\": " + String(ax) + ", \"y\": " + String(ay) + ", \"z\": " + String(az) + "}],";
  payload += "\"heart_rate\": " + String(hr);
  payload += "}";

  pTxCharacteristic->setValue((uint8_t*)payload.c_str(), payload.length());
  pTxCharacteristic->notify();
  delay(500);
}
