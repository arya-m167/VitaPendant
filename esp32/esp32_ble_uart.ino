/*
  VitaPendant ESP32-S3 - Real Sensor Data Collection
  Collects data from MPU6050 IMU and I2S microphone, sends via BLE UART
  
  Hardware Connections:
  - MPU6050: SDA=GPIO8, SCL=GPIO9 (I2C)
  - INMP441 Microphone: SCK=GPIO14, WS=GPIO15, SD=GPIO32 (I2S)
  - Buzzer: GPIO2
  - LED: GPIO2 (built-in)
  
  Required Libraries (install via Library Manager):
  - Adafruit MPU6050
  - Adafruit Unified Sensor
  - ESP32 I2S (built-in)
*/

#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEServer.h>
#include <BLE2902.h>
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <driver/i2s.h>

Adafruit_MPU6050 mpu;

BLEServer* pServer = nullptr;
BLECharacteristic* pTxCharacteristic = nullptr; // notify -> central
BLECharacteristic* pRxCharacteristic = nullptr; // write <- central

const int BUZZER_PIN = 2; // Buzzer pin
const int LED_PIN = 2;    // Built-in LED

// I2S Microphone Configuration
#define I2S_WS 15
#define I2S_SD 32
#define I2S_SCK 14
#define I2S_PORT I2S_NUM_0
#define SAMPLE_RATE 16000
#define SAMPLE_BUFFER_SIZE 512

// UUIDs for Nordic UART Service (compatible with Web Bluetooth)
#define SERVICE_UUID           "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
#define CHARACTERISTIC_UUID_RX "6E400002-B5A3-F393-E0A9-E50E24DCCA9E" // Write from central
#define CHARACTERISTIC_UUID_TX "6E400003-B5A3-F393-E0A9-E50E24DCCA9E" // Notify to central

bool deviceConnected = false;
int loopCount = 0;

// Callback for incoming BLE writes (e.g., ALERT command from web app)
class RxCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *pChar) {
    String val = String(pChar->getValue().c_str());
    if (val.length() > 0) {
      Serial.print("Received: ");
      Serial.println(val);
      
      if (val == "ALERT") {
        // Trigger buzzer/LED alert
        Serial.println("ALERT triggered!");
        for (int i = 0; i < 3; i++) {
          digitalWrite(BUZZER_PIN, HIGH);
          digitalWrite(LED_PIN, HIGH);
          delay(200);
          digitalWrite(BUZZER_PIN, LOW);
          digitalWrite(LED_PIN, LOW);
          delay(200);
        }
      }
    }
  }
};

// Connection status callbacks
class ServerCallbacks: public BLEServerCallbacks {
  void onConnect(BLEServer* pServer) {
    deviceConnected = true;
    Serial.println("✅ Device connected!");
    digitalWrite(LED_PIN, HIGH);
  }

  void onDisconnect(BLEServer* pServer) {
    deviceConnected = false;
    Serial.println("❌ Device disconnected!");
    digitalWrite(LED_PIN, LOW);
    
    // Restart advertising
    BLEDevice::startAdvertising();
    Serial.println("🔄 Restarted advertising");
  }
};

// Initialize I2S for microphone
void setupI2S() {
  i2s_config_t i2s_config = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
    .sample_rate = SAMPLE_RATE,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT,
    .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
    .communication_format = I2S_COMM_FORMAT_I2S,
    .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count = 4,
    .dma_buf_len = 1024,
    .use_apll = false,
    .tx_desc_auto_clear = false,
    .fixed_mclk = 0
  };

  i2s_pin_config_t pin_config = {
    .bck_io_num = I2S_SCK,
    .ws_io_num = I2S_WS,
    .data_out_num = I2S_PIN_NO_CHANGE,
    .data_in_num = I2S_SD
  };

  i2s_driver_install(I2S_PORT, &i2s_config, 0, NULL);
  i2s_set_pin(I2S_PORT, &pin_config);
}

// Read audio amplitude from microphone
float readMicrophoneAmplitude() {
  int32_t samples[SAMPLE_BUFFER_SIZE];
  size_t bytes_read;
  
  i2s_read(I2S_PORT, &samples, sizeof(samples), &bytes_read, portMAX_DELAY);
  
  // Calculate RMS amplitude
  float sum = 0;
  int samples_read = bytes_read / sizeof(int32_t);
  for (int i = 0; i < samples_read; i++) {
    float sample = samples[i] / 2147483648.0; // Normalize to -1.0 to 1.0
    sum += sample * sample;
  }
  
  return sqrt(sum / samples_read) * 100.0; // Scale to 0-100
}

void setup() {
  Serial.begin(115200);
  delay(1000); // Give USB-CDC time to initialize on ESP32-S3
  Serial.println("\n🚀 VitaPendant ESP32-S3 Starting...");
  
  // Setup pins
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
  digitalWrite(LED_PIN, LOW);
  
  // Initialize I2C for MPU6050
  Wire.begin(8, 9); // SDA=8, SCL=9
  
  // Initialize MPU6050
  Serial.println("🔧 Initializing MPU6050...");
  if (!mpu.begin()) {
    Serial.println("❌ Failed to find MPU6050 chip!");
    while (1) {
      digitalWrite(LED_PIN, HIGH);
      delay(100);
      digitalWrite(LED_PIN, LOW);
      delay(100);
    }
  }
  Serial.println("✅ MPU6050 Found!");
  
  // Configure MPU6050
  mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
  mpu.setGyroRange(MPU6050_RANGE_500_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
  
  // Initialize I2S Microphone
  Serial.println("🎤 Initializing I2S Microphone...");
  setupI2S();
  Serial.println("✅ Microphone Ready!");
  
  // Initialize BLE
  Serial.println(" Initializing BLE...");
  BLEDevice::init("VitaPendant-ESP32");
  
  // Create BLE Server
  pServer = BLEDevice::createServer();
  pServer->setCallbacks(new ServerCallbacks());
  
  // Create BLE Service
  BLEService *pService = pServer->createService(SERVICE_UUID);
  
  // Create TX characteristic (ESP32 -> Central)
  pTxCharacteristic = pService->createCharacteristic(
    CHARACTERISTIC_UUID_TX,
    BLECharacteristic::PROPERTY_NOTIFY
  );
  pTxCharacteristic->addDescriptor(new BLE2902());
  
  // Create RX characteristic (Central -> ESP32)
  pRxCharacteristic = pService->createCharacteristic(
    CHARACTERISTIC_UUID_RX,
    BLECharacteristic::PROPERTY_WRITE
  );
  pRxCharacteristic->setCallbacks(new RxCallbacks());
  
  // Start the service
  pService->start();
  
  // Start advertising
  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(SERVICE_UUID);
  pAdvertising->setScanResponse(true);
  pAdvertising->setMinPreferred(0x06);
  pAdvertising->setMaxPreferred(0x12);
  BLEDevice::startAdvertising();
  
  Serial.println("✅ BLE UART Service Started!");
  Serial.println("📱 Waiting for connection...");
  Serial.println("Device name: VitaPendant-ESP32");
  
  // Blink LED to indicate ready
  for (int i = 0; i < 3; i++) {
    digitalWrite(LED_PIN, HIGH);
    delay(100);
    digitalWrite(LED_PIN, LOW);
    delay(100);
  }
}

void loop() {
  if (deviceConnected) {
    loopCount++;
    
    // Read real sensor data from MPU6050
    sensors_event_t a, g, temp;
    mpu.getEvent(&a, &g, &temp);
    
    // Get accelerometer values in g-force
    float ax = a.acceleration.x / 9.81;  // Convert m/s² to g
    float ay = a.acceleration.y / 9.81;
    float az = a.acceleration.z / 9.81;
    
    // Read microphone amplitude
    float soundLevel = readMicrophoneAmplitude();
    
    // Calculate step count (simple threshold-based)
    static int stepCount = 0;
    static float lastAz = 0;
    float azDiff = abs(az - lastAz);
    if (azDiff > 0.3) { // Step detected
      stepCount++;
    }
    lastAz = az;
    
    // Simulate heart rate and SpO2 (replace with MAX30102 if available)
    int hr = 60 + random(0, 40);
    int spo2 = 94 + random(0, 6);
    
    // Build JSON payload with real sensor data
    String payload = "{";
    payload += "\"accel\": [{\"x\": " + String(ax, 3) + ", \"y\": " + String(ay, 3) + ", \"z\": " + String(az, 3) + "}],";
    payload += "\"heart_rate\": " + String(hr) + ",";
    payload += "\"spo2\": " + String(spo2) + ",";
    payload += "\"steps\": " + String(stepCount) + ",";
    payload += "\"sound\": " + String(soundLevel, 2) + ",";
    payload += "\"audio_features\": []";
    payload += "}";
    
    // Send data via BLE
    pTxCharacteristic->setValue((uint8_t*)payload.c_str(), payload.length());
    pTxCharacteristic->notify();
    
    // Debug output
    Serial.print("📊 Accel: ");
    Serial.print(ax, 2); Serial.print("g, ");
    Serial.print(ay, 2); Serial.print("g, ");
    Serial.print(az, 2); Serial.print("g | ");
    Serial.print("🎤 Sound: ");
    Serial.print(soundLevel, 1);
    Serial.print(" | 🚶 Steps: ");
    Serial.println(stepCount);
    
    delay(1500); // Send data every 1.5 seconds
  } else {
    // Not connected - blink LED slowly
    digitalWrite(LED_PIN, HIGH);
    delay(1000);
    digitalWrite(LED_PIN, LOW);
    delay(1000);
  }
}

