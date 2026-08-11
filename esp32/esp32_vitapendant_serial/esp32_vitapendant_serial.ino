#include <Arduino.h>
#include <Wire.h>
#include <math.h>

#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <MAX30105.h>

#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

// Pin map (SDA=8, SCL=9)
static const int PIN_I2C_SDA = 8;
static const int PIN_I2C_SCL = 9;
static const int PIN_MIC_OUT = 5;
static const int PIN_BUZZER = 4;
static const bool BUZZER_ACTIVE_HIGH = false;

// BLE Nordic UART Service (NUS) UUIDs
static const char *BLE_SERVICE_UUID = "6E400001-B5A3-F393-E0A9-E50E24DCCA9E";
static const char *BLE_CHAR_UUID_RX = "6E400002-B5A3-F393-E0A9-E50E24DCCA9E";
static const char *BLE_CHAR_UUID_TX = "6E400003-B5A3-F393-E0A9-E50E24DCCA9E";

Adafruit_MPU6050 mpu;
MAX30105 max3010x;

BLECharacteristic *bleTx = nullptr;
bool bleConnected = false;

// Sampling intervals (ms)
static const uint32_t MPU_INTERVAL_MS = 20;  // 50 Hz
static const uint32_t MAX_INTERVAL_MS = 10;  // 100 Hz
static const uint32_t OUT_INTERVAL_MS = 40;  // 25 Hz emit

// Latest sensor samples
float ax = 0.0f, ay = 0.0f, az = 0.0f;
float gx = 0.0f, gy = 0.0f, gz = 0.0f;
float tempC = 0.0f;
uint32_t ir = 0, red = 0;
int micState = 0;
float heartRateBpm = 0.0f;
uint8_t spo2Value = 0;
uint32_t stepCount = 0;

bool mpuOk = false;
bool maxOk = false;
bool fallState = false;

uint32_t lastMpuMs = 0;
uint32_t lastMaxMs = 0;
uint32_t lastOutMs = 0;
uint32_t lastStepMs = 0;

static const float STEP_THRESHOLD = 1.2f;
static const uint32_t STEP_DEBOUNCE_MS = 300;
static const float GRAVITY_MS2 = 9.80665f;
static const uint8_t HR_AVG_SAMPLES = 4;
float hrHistory[HR_AVG_SAMPLES] = {0};
uint8_t hrIndex = 0;

class ServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer *server) override {
    bleConnected = true;
  }
  void onDisconnect(BLEServer *server) override {
    bleConnected = false;
    server->getAdvertising()->start();
  }
};

class RxCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *characteristic) override {
    String value = characteristic->getValue();
    if (value == "FALL:1" || value == "FALL_DETECTED") {
      if (!fallState) {
        digitalWrite(PIN_BUZZER, BUZZER_ACTIVE_HIGH ? HIGH : LOW);
      }
      fallState = true;
    } else if (value == "FALL:0") {
      fallState = false;
      digitalWrite(PIN_BUZZER, BUZZER_ACTIVE_HIGH ? LOW : HIGH);
    }
  }
};

static void bleSendLine(const String &line) {
  if (!bleConnected || bleTx == nullptr) {
    return;
  }

  const size_t maxChunk = 160;
  size_t offset = 0;
  while (offset < line.length()) {
    size_t len = min(maxChunk, line.length() - offset);
    bleTx->setValue((uint8_t *)line.c_str() + offset, len);
    bleTx->notify();
    offset += len;
    delay(5);
  }
}

static void scanI2C() {
  Serial.println("I2C scan...");
  uint8_t count = 0;
  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.print(" - Found: 0x");
      if (addr < 16) Serial.print('0');
      Serial.println(addr, HEX);
      count++;
    }
  }
  if (count == 0) {
    Serial.println(" - No I2C devices found.");
  }
}

static void readMpu() {
  sensors_event_t a, g, t;
  mpu.getEvent(&a, &g, &t);
  ax = a.acceleration.x;
  ay = a.acceleration.y;
  az = a.acceleration.z;
  gx = g.gyro.x;
  gy = g.gyro.y;
  gz = g.gyro.z;
  tempC = t.temperature;
}

static void readMax() {
  if (max3010x.available()) {
    red = max3010x.getRed();
    ir = max3010x.getIR();
    max3010x.nextSample();
  }
}

static void updateHeartRate(uint32_t irValue) {
  static float irMean = 0.0f;
  static float irVar = 0.0f;
  static bool prevAbove = false;
  static uint32_t lastBeatMs = 0;

  if (irValue < 5000) {
    heartRateBpm = 0.0f;
    return;
  }

  float diff = (float)irValue - irMean;
  irMean = 0.99f * irMean + 0.01f * (float)irValue;
  irVar = 0.99f * irVar + 0.01f * diff * diff;
  float threshold = irMean + 0.5f * sqrtf(irVar);

  bool above = irValue > threshold;
  uint32_t now = millis();
  if (above && !prevAbove) {
    uint32_t delta = now - lastBeatMs;
    if (delta > 300 && delta < 2000) {
      float bpm = 60000.0f / (float)delta;
      hrHistory[hrIndex] = bpm;
      hrIndex = (hrIndex + 1) % HR_AVG_SAMPLES;
      float sum = 0.0f;
      uint8_t count = 0;
      for (uint8_t i = 0; i < HR_AVG_SAMPLES; i++) {
        if (hrHistory[i] > 0.0f) {
          sum += hrHistory[i];
          count++;
        }
      }
      if (count > 0) {
        heartRateBpm = sum / (float)count;
      }
    }
    lastBeatMs = now;
  }
  prevAbove = above;
}

static void updateSpo2(uint32_t irValue, uint32_t redValue) {
  static float irDc = 0.0f;
  static float redDc = 0.0f;
  static float irAc = 0.0f;
  static float redAc = 0.0f;

  if (irValue < 5000 || redValue < 5000) {
    spo2Value = 0;
    return;
  }

  irDc = 0.99f * irDc + 0.01f * (float)irValue;
  redDc = 0.99f * redDc + 0.01f * (float)redValue;
  irAc = 0.99f * irAc + 0.01f * fabsf((float)irValue - irDc);
  redAc = 0.99f * redAc + 0.01f * fabsf((float)redValue - redDc);

  if (irAc > 0.0f && redAc > 0.0f && irDc > 0.0f && redDc > 0.0f) {
    float ratio = (redAc / redDc) / (irAc / irDc);
    float spo2f = 110.0f - 25.0f * ratio;
    spo2f = constrain(spo2f, 70.0f, 100.0f);
    spo2Value = (uint8_t)(spo2f + 0.5f);
  }
}

static void updateSteps(float axVal, float ayVal, float azVal) {
  float mag = sqrtf(axVal * axVal + ayVal * ayVal + azVal * azVal);
  float delta = fabsf(mag - GRAVITY_MS2);
  uint32_t now = millis();
  if (delta > STEP_THRESHOLD && (now - lastStepMs) > STEP_DEBOUNCE_MS) {
    stepCount++;
    lastStepMs = now;
  }
}

static void emitPacket() {
  String line = "{";
  line += "\"ts\":" + String(millis());
  line += ",\"mpu_ok\":" + String(mpuOk ? 1 : 0);
  line += ",\"max_ok\":" + String(maxOk ? 1 : 0);
  line += ",\"ax\":" + String(ax, 3);
  line += ",\"ay\":" + String(ay, 3);
  line += ",\"az\":" + String(az, 3);
  line += ",\"gx\":" + String(gx, 3);
  line += ",\"gy\":" + String(gy, 3);
  line += ",\"gz\":" + String(gz, 3);
  line += ",\"temp\":" + String(tempC, 2);
  line += ",\"heart_rate\":" + String((int)roundf(heartRateBpm));
  line += ",\"spo2\":" + String(spo2Value);
  line += ",\"steps\":" + String(stepCount);
  line += ",\"ir\":" + String(ir);
  line += ",\"red\":" + String(red);
  line += ",\"mic\":" + String(micState);
  line += "}\n";

  Serial.print(line);
  bleSendLine(line);
}

void setup() {
  Serial.begin(115200);
  delay(200);

  pinMode(PIN_MIC_OUT, INPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, BUZZER_ACTIVE_HIGH ? LOW : HIGH);

  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  Wire.setClock(400000);
  scanI2C();

  mpuOk = mpu.begin();
  if (mpuOk) {
    mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
    mpu.setGyroRange(MPU6050_RANGE_500_DEG);
    mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
  }

  maxOk = max3010x.begin(Wire, I2C_SPEED_FAST);
  if (maxOk) {
    max3010x.setup(0x1F, 4, 2, 100, 411, 4096);
    max3010x.setPulseAmplitudeRed(0x1F);
    max3010x.setPulseAmplitudeIR(0x1F);
  }

  BLEDevice::init("VitaPendant");
  BLEServer *server = BLEDevice::createServer();
  server->setCallbacks(new ServerCallbacks());

  BLEService *service = server->createService(BLE_SERVICE_UUID);
  bleTx = service->createCharacteristic(
      BLE_CHAR_UUID_TX,
      BLECharacteristic::PROPERTY_NOTIFY
  );
  bleTx->addDescriptor(new BLE2902());

  BLECharacteristic *bleRx = service->createCharacteristic(
      BLE_CHAR_UUID_RX,
      BLECharacteristic::PROPERTY_WRITE
  );
  bleRx->setCallbacks(new RxCallbacks());

  service->start();

  BLEAdvertising *advertising = BLEDevice::getAdvertising();
  advertising->addServiceUUID(BLE_SERVICE_UUID);
  advertising->setScanResponse(true);
  advertising->setMinPreferred(0x06);
  advertising->setMinPreferred(0x12);
  advertising->start();
}

void loop() {
  uint32_t now = millis();

  if (now - lastMpuMs >= MPU_INTERVAL_MS) {
    lastMpuMs = now;
    if (mpuOk) {
      readMpu();
      updateSteps(ax, ay, az);
    }
  }

  if (now - lastMaxMs >= MAX_INTERVAL_MS) {
    lastMaxMs = now;
    if (maxOk) {
      readMax();
      updateHeartRate(ir);
      updateSpo2(ir, red);
    }
  }

  micState = digitalRead(PIN_MIC_OUT) ? 1 : 0;

  digitalWrite(PIN_BUZZER, (fallState ^ !BUZZER_ACTIVE_HIGH) ? HIGH : LOW);

  if (now - lastOutMs >= OUT_INTERVAL_MS) {
    lastOutMs = now;
    emitPacket();
  }
}