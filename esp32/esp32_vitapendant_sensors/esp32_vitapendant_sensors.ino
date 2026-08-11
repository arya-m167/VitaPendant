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

// Pin map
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

// ============ I2C SCAN FUNCTION ============
static void scanI2C() {
  Serial.println("\n🔍 I2C Bus Scan:");
  uint8_t count = 0;
  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.print("   ✅ Found device at 0x");
      if (addr < 16) Serial.print('0');
      Serial.print(addr, HEX);
      
      // Identify devices
      if (addr == 0x68) Serial.println(" (MPU6050)");
      else if (addr == 0x69) Serial.println(" (MPU6050 Alt)");
      else if (addr == 0x57) Serial.println(" (MAX30102 Default)");
      else if (addr == 0x58) Serial.println(" (MAX30102 Alt)");
      else Serial.println();
      
      count++;
    }
  }
  if (count == 0) {
    Serial.println("   ❌ No I2C devices found!");
    Serial.println("   Check: 1. Wiring (SDA=8, SCL=9)");
    Serial.println("         2. Power (3.3V and GND)");
    Serial.println("         3. Pull-up resistors (4.7kΩ on SDA/SCL)");
  } else {
    Serial.print("   📍 Total devices: ");
    Serial.println(count);
  }
}

// ============ BLE CALLBACKS ============
class ServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer *server) override {
    bleConnected = true;
    Serial.println("\n✅ Website connected via BLE");
  }
  void onDisconnect(BLEServer *server) override {
    bleConnected = false;
    Serial.println("\n❌ Website disconnected");
    server->getAdvertising()->start();
  }
};

class RxCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *characteristic) override {
    String value = characteristic->getValue();
    Serial.print("📩 Received command: ");
    Serial.println(value);
    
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

// ============ BLE SEND FUNCTION ============
static void bleSendLine(const String &line) {
  if (!bleConnected || bleTx == nullptr) {
    return;
  }
  bleTx->setValue((uint8_t *)line.c_str(), line.length());
  bleTx->notify();
}

// ============ SENSOR READ FUNCTIONS ============
static void readMpu() {
  sensors_event_t a, g, t;
  if (mpu.getEvent(&a, &g, &t)) {
    ax = a.acceleration.x;
    ay = a.acceleration.y;
    az = a.acceleration.z;
    gx = g.gyro.x;
    gy = g.gyro.y;
    gz = g.gyro.z;
    tempC = t.temperature;
  }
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
  line += "\"ts\":" + String(millis()) + ",";
  line += "\"hr\":" + String((int)roundf(heartRateBpm)) + ",";
  line += "\"spo2\":" + String(spo2Value) + ",";
  line += "\"steps\":" + String(stepCount) + ",";
  line += "\"ax\":" + String(ax, 2) + ",";
  line += "\"ay\":" + String(ay, 2) + ",";
  line += "\"az\":" + String(az, 2) + ",";
  line += "\"temp\":" + String(tempC, 1) + ",";
  line += "\"ir\":" + String(ir) + ",";
  line += "\"mic\":" + String(micState) + ",";
  line += "\"fall\":" + String(fallState ? 1 : 0);
  line += "}";

  Serial.println("📤 " + line);
  bleSendLine(line);
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(2000);  // Wait for serial monitor
  
  Serial.println("\n========================================");
  Serial.println("   VITAPENDANT SENSOR DIAGNOSTIC");
  Serial.println("========================================\n");

  pinMode(PIN_MIC_OUT, INPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, BUZZER_ACTIVE_HIGH ? LOW : HIGH);

  // Initialize I2C
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  Wire.setClock(100000);  // Start with 100kHz for reliability
  delay(100);
  
  // SCAN I2C BUS FIRST
  scanI2C();
  
  Serial.println("\n🔧 Initializing sensors...");

  // ============ MPU6050 INIT ============
  Serial.print("\n📦 MPU6050: ");
  mpuOk = mpu.begin(0x68);  // Explicit address
  if (!mpuOk) {
    Serial.print("Failed at 0x68, trying 0x69... ");
    mpuOk = mpu.begin(0x69);
  }
  
  if (mpuOk) {
    Serial.println("✅");
    mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
    mpu.setGyroRange(MPU6050_RANGE_500_DEG);
    mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
    Serial.println("   - Configured: 8G, 500°/s, 21Hz");
    
    // Test read
    sensors_event_t a, g, t;
    mpu.getEvent(&a, &g, &t);
    Serial.print("   - Test reading: ");
    Serial.print(a.acceleration.x, 1);
    Serial.print(", ");
    Serial.print(a.acceleration.y, 1);
    Serial.print(", ");
    Serial.println(a.acceleration.z, 1);
  } else {
    Serial.println("❌ FAILED");
    Serial.println("   Check: 1. I2C address (should be 0x68 or 0x69)");
    Serial.println("         2. Power supply (3.3V)");
    Serial.println("         3. Pull-up resistors");
  }

  // ============ MAX30102 INIT ============
  Serial.print("\n❤️  MAX30102: ");
  
  // Try different addresses
  maxOk = max3010x.begin(Wire, I2C_SPEED_STANDARD, 0x57);
  if (!maxOk) {
    maxOk = max3010x.begin(Wire, I2C_SPEED_STANDARD, 0x58);
  }
  
  if (maxOk) {
    Serial.println("✅");
    
    // Configure sensor
    byte ledBrightness = 0x1F;  // Medium brightness
    byte sampleAverage = 4;      // Average 4 samples
    byte ledMode = 2;           // Red + IR
    int sampleRate = 100;       // 100 samples/sec
    int pulseWidth = 411;       // 411μs
    int adcRange = 4096;       // 4096 ADC range
    
    max3010x.setup(ledBrightness, sampleAverage, ledMode, sampleRate, pulseWidth, adcRange);
    max3010x.setPulseAmplitudeRed(0x1F);
    max3010x.setPulseAmplitudeIR(0x1F);
    
    Serial.println("   - Configured: 100Hz, 411μs, 4096 ADC");
    
    // Test read
    delay(100);
    if (max3010x.available()) {
      uint32_t testIR = max3010x.getIR();
      Serial.print("   - Test reading: IR=");
      Serial.println(testIR);
    }
  } else {
    Serial.println("❌ FAILED");
    Serial.println("   Check: 1. I2C address (0x57 or 0x58)");
    Serial.println("         2. Power supply (3.3V)");
    Serial.println("         3. Pull-up resistors");
    Serial.println("         4. Sensor type (MAX30102 vs MAX30105)");
  }

  // ============ BLE INIT ============
  Serial.println("\n📡 Initializing BLE...");
  
  BLEDevice::init("VitaPendant");
  BLEServer *server = BLEDevice::createServer();
  server->setCallbacks(new ServerCallbacks());

  BLEService *service = server->createService(BLE_SERVICE_UUID);
  
  bleTx = service->createCharacteristic(
      BLE_CHAR_UUID_TX,
      BLECharacteristic::PROPERTY_NOTIFY | BLECharacteristic::PROPERTY_READ
  );
  bleTx->addDescriptor(new BLE2902());
  bleTx->setValue("Ready");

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
  
  Serial.println("✅ BLE ready - Device name: VitaPendant");
  
  // ============ SUMMARY ============
  Serial.println("\n========================================");
  Serial.println("📋 INITIALIZATION SUMMARY:");
  Serial.print("   MPU6050: ");
  Serial.println(mpuOk ? "✅ OK" : "❌ FAILED");
  Serial.print("   MAX30102: ");
  Serial.println(maxOk ? "✅ OK" : "❌ FAILED");
  
  if (!mpuOk && !maxOk) {
    Serial.println("\n⚠️  CRITICAL: No sensors detected!");
    Serial.println("   Check I2C wiring immediately!");
    Serial.println("   SDA → GPIO8, SCL → GPIO9");
    Serial.println("   VCC → 3.3V, GND → GND");
    Serial.println("   Add 4.7kΩ pull-up resistors on SDA/SCL");
  }
  
  Serial.println("========================================\n");
}

// ============ LOOP ============
void loop() {
  uint32_t now = millis();

  // Read MPU6050
  if (mpuOk && (now - lastMpuMs >= MPU_INTERVAL_MS)) {
    lastMpuMs = now;
    readMpu();
    updateSteps(ax, ay, az);
  }

  // Read MAX30102
  if (maxOk && (now - lastMaxMs >= MAX_INTERVAL_MS)) {
    lastMaxMs = now;
    readMax();
    if (ir > 5000) {  // Only process if finger detected
      updateHeartRate(ir);
      updateSpo2(ir, red);
    } else {
      heartRateBpm = 0;
      spo2Value = 0;
    }
  }

  micState = digitalRead(PIN_MIC_OUT) ? 1 : 0;
  digitalWrite(PIN_BUZZER, (fallState ^ !BUZZER_ACTIVE_HIGH) ? HIGH : LOW);

  // Send data every 40ms
  if (now - lastOutMs >= OUT_INTERVAL_MS) {
    lastOutMs = now;
    emitPacket();
  }

  // Restart advertising if disconnected
  if (!bleConnected) {
    static uint32_t lastAdv = 0;
    if (now - lastAdv > 1000) {
      lastAdv = now;
      BLEDevice::getAdvertising()->start();
    }
  }
}