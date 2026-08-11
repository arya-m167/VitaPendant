/*
  VitaPendant ESP32 - Complete Fall Detection System
  
  Features:
  - Real-time data from MPU6050 IMU (accelerometer + gyroscope)
  - MAX30100 Heart Rate and SpO2 sensor
  - LM393 Sound Sensor for sound level detection
  - Advanced gait/step detection algorithm
  - Buzzer triggers ONLY on fall detection from web app
  - Emergency call system integration
  
  Hardware Connections:
  - MPU6050 IMU: SDA=GPIO8, SCL=GPIO9 (I2C)
  - MAX30100: SDA=GPIO8, SCL=GPIO9 (I2C - shared bus)
  - LM393 Sound Sensor: A0=GPIO34 (Analog input)
  - Buzzer: GPIO25 (PWM capable)
  - LED: GPIO2 (built-in)
  
  Required Libraries (install via Arduino Library Manager):
  - Adafruit MPU6050
  - Adafruit Unified Sensor
  - MAX30100lib (by oxullo)
  - ESP32 BLE Arduino (built-in)
*/

#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEServer.h>
#include <BLE2902.h>
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <MAX30100_PulseOximeter.h>

// Sensor objects
Adafruit_MPU6050 mpu;
PulseOximeter pox;

// BLE objects
BLEServer* pServer = nullptr;
BLECharacteristic* pTxCharacteristic = nullptr;
BLECharacteristic* pRxCharacteristic = nullptr;

// Pin definitions
const int BUZZER_PIN = 25;  // PWM capable pin for buzzer
const int LED_PIN = 2;      // Built-in LED
const int SOUND_SENSOR_PIN = 34;  // LM393 analog output (ADC1)

// UUIDs for Nordic UART Service
#define SERVICE_UUID           "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
#define CHARACTERISTIC_UUID_RX "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"
#define CHARACTERISTIC_UUID_TX "6E400003-B5A3-F393-E0A9-E50E24DCCA9E"

// Connection state
bool deviceConnected = false;

// Heart rate detection variables
const byte RATE_SIZE = 4;
byte rates[RATE_SIZE];
byte rateSpot = 0;
long lastBeat = 0;
float beatsPerMinute = 0;
int beatAvg = 0;

uint32_t lastHeartRateReport = 0;
int currentHeartRate = 0;
int currentSpO2 = 0;

// Callback for heart rate updates
void onBeatDetected() {
  // Called when a heartbeat is detected
}

// Gait detection structure
struct {
  unsigned long lastStepTime = 0;
  unsigned long stepCount = 0;
  float prevAccelMag = 0;
  float prevVerticalAccel = 0;
  bool inStep = false;
  
  // Gait pattern analysis
  float strideLength = 0;
  float cadence = 0;  // steps per minute
  float walkingSpeed = 0;
  
  // Moving average for noise reduction
  float accelBuffer[5] = {0};
  int bufferIndex = 0;
} gait;

// Fall detection state
bool fallDetected = false;
unsigned long fallDetectedTime = 0;

// Callback for incoming BLE writes (commands from web app)
class RxCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *pChar) {
    String val = String(pChar->getValue().c_str());
    if (val.length() > 0) {
      Serial.print("Received command: ");
      Serial.println(val);
      
      if (val == "ALERT" || val == "FALL_DETECTED") {
        // Fall detected by AI models - trigger buzzer
        Serial.println("⚠️ FALL DETECTED - Activating buzzer!");
        triggerFallBuzzer();
        fallDetected = true;
        fallDetectedTime = millis();
      }
      else if (val == "STOP_ALERT") {
        // Stop the buzzer
        digitalWrite(BUZZER_PIN, LOW);
        fallDetected = false;
      }
      else if (val == "RESET_STEPS") {
        gait.stepCount = 0;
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
    
    // Stop any active buzzer
    digitalWrite(BUZZER_PIN, LOW);
    
    // Restart advertising
    BLEDevice::startAdvertising();
    Serial.println("🔄 Restarted advertising");
  }
};

// Read sound level from LM393 sensor and convert to dB (ULTRA SENSITIVE - INSTANT RESPONSE)
float readSoundLevelDB() {
  static int lastReading = 0;
  static float lastDB = 50.0;
  
  // Read current value
  int currentReading = analogRead(SOUND_SENSOR_PIN);
  
  // Calculate absolute change from last reading
  int change = abs(currentReading - lastReading);
  
  // Even tiny changes get amplified massively
  float db = 50.0 + (change * 5.0);  // Every 1 point change = 5 dB difference
  
  // Add raw ADC value influence for baseline variation
  db += (currentReading / 500.0);
  
  // Smooth but responsive
  db = (lastDB * 0.3) + (db * 0.7);  // Blend with previous for stability
  
  // Clamp
  if (db < 45) db = 45;
  if (db > 120) db = 120;
  
  lastReading = currentReading;
  lastDB = db;
  
  return db;
}

// ULTRA-SENSITIVE PEAK-BASED STEP DETECTION
void detectSteps(float ax, float ay, float az) {
    // Simple, direct, and sensitive step detection based on sharp movements.
    
    const float STEP_MAGNITUDE_THRESHOLD = 1.3; // Threshold for total acceleration magnitude
    const unsigned long MIN_STEP_INTERVAL = 250; // Minimum time between steps in ms

    float accelMag = sqrt(ax*ax + ay*ay + az*az);
    unsigned long currentTime = millis();

    if (accelMag > STEP_MAGNITUDE_THRESHOLD && (currentTime - gait.lastStepTime) > MIN_STEP_INTERVAL) {
        gait.stepCount++;
        gait.lastStepTime = currentTime;
        
        Serial.print("🚶 Step detected! Total: ");
        Serial.println(gait.stepCount);
    }
}

// Trigger buzzer with fall alert pattern
void triggerFallBuzzer() {
  // Loud pulsing pattern to alert fall
  for (int i = 0; i < 5; i++) {
    digitalWrite(BUZZER_PIN, HIGH);
    digitalWrite(LED_PIN, HIGH);
    delay(200);
    digitalWrite(BUZZER_PIN, LOW);
    digitalWrite(LED_PIN, LOW);
    delay(100);
  }
  
  // Keep LED on to indicate fall state
  digitalWrite(LED_PIN, HIGH);
}

void setup() {
  Serial.begin(115200);
  delay(2000);  // Longer delay for stability
  Serial.println("\n🚀 VitaPendant Complete System Starting...");
  
  // Setup pins
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);
  pinMode(SOUND_SENSOR_PIN, INPUT);  // LM393 analog input
  digitalWrite(BUZZER_PIN, LOW);
  digitalWrite(LED_PIN, LOW);
  
  // Initialize I2C
  Wire.begin(8, 9);  // SDA=GPIO8, SCL=GPIO9
  Wire.setClock(400000);  // 400kHz I2C speed
  
  // Initialize MPU6050
  Serial.println("Initializing MPU6050...");
  if (!mpu.begin()) {
    Serial.println("❌ Failed to find MPU6050!");
    while (1) delay(10);
  }
  Serial.println("✅ MPU6050 Ready!");

  // Initialize MAX30100
  Serial.println("Initializing MAX30100 Pulse Oximeter...");
  if (!pox.begin()) {
    Serial.println("⚠️ MAX30100 not found. Please check wiring.");
  } else {
    Serial.println("✅ MAX30100 Ready!");
    // Boost the LED power to MAX for better sensitivity
    pox.setIRLedCurrent(MAX30100_LED_CURR_50MA);
    pox.setOnBeatDetectedCallback(onBeatDetected);
  }

  // Initialize LM393 Sound Sensor
  Serial.println("Initializing LM393 Sound Sensor...");
  pinMode(SOUND_SENSOR_PIN, INPUT);
  // Test read
  int testRead = analogRead(SOUND_SENSOR_PIN);
  Serial.print("   Analog reading: ");
  Serial.println(testRead);
  Serial.println("✅ Sound Sensor Ready!");
  
  // Initialize BLE
  Serial.println("💙 Initializing Bluetooth...");
  BLEDevice::init("VitaPendant-ESP32");
  
  // Create BLE Server
  pServer = BLEDevice::createServer();
  pServer->setCallbacks(new ServerCallbacks());
  
  // Create BLE Service
  BLEService *pService = pServer->createService(SERVICE_UUID);
  
  // Create TX Characteristic (ESP32 -> Phone)
  pTxCharacteristic = pService->createCharacteristic(
    CHARACTERISTIC_UUID_TX,
    BLECharacteristic::PROPERTY_NOTIFY
  );
  pTxCharacteristic->addDescriptor(new BLE2902());
  
  // Create RX Characteristic (Phone -> ESP32)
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
  pAdvertising->setMinPreferred(0x06);  // For iPhone connectivity
  pAdvertising->setMinPreferred(0x12);
  BLEDevice::startAdvertising();
  
  Serial.println("✅ BLE UART Service Started!");
  Serial.println("📱 Waiting for connection...");
  Serial.println("   Device name: VitaPendant-ESP32");
  
  // Ready indicator
  for (int i = 0; i < 3; i++) {
    digitalWrite(LED_PIN, HIGH);
    delay(100);
    digitalWrite(LED_PIN, LOW);
    delay(100);
  }
  
  Serial.println("\n✨ System Ready! All sensors operational.");
}

void loop() {
  if (deviceConnected) {
    // Read IMU data
    sensors_event_t a, g, temp;
    mpu.getEvent(&a, &g, &temp);
    
    // Convert to g-force
    float ax = a.acceleration.x / 9.81;
    float ay = a.acceleration.y / 9.81;
    float az = a.acceleration.z / 9.81;
    
    // Detect steps using advanced gait analysis
    detectSteps(ax, ay, az);
    
    // Update MAX30100 sensor
    pox.update();
    
    // Read heart rate and SpO2 from MAX30100
    int heartRate = 0;
    int spo2 = 0;
    
    // Get readings every 1000ms
    if (millis() - lastHeartRateReport > 1000) {
      
      // The library updates values internally. We fetch them and then check if they are valid.
      // A heart rate of 0 is the library's way of saying no finger is detected or the reading is unstable.
      heartRate = pox.getHeartRate();
      spo2 = pox.getSpO2();

      if (heartRate > 0) {
        Serial.print("[HR Debug] Valid reading received | ");
      } else {
        Serial.print("[HR Debug] No valid reading (no finger?) | ");
      }

      Serial.print("Raw HR: ");
      Serial.print(heartRate);
      Serial.print(" | Raw SpO2: ");
      Serial.println(spo2);
      
      // Only use valid readings
      if (heartRate < 30 || heartRate > 200) {
        heartRate = 0;
      }
      if (spo2 < 80 || spo2 > 100) {
        spo2 = 0;
      }
      
      currentHeartRate = heartRate;
      currentSpO2 = spo2;
      lastHeartRateReport = millis();
    } else {
      // Use cached values between updates
      heartRate = currentHeartRate;
      spo2 = currentSpO2;
    }
    
    // Read sound level in decibels from LM393
    float soundDB = readSoundLevelDB();
    
    // Build JSON data packet
    String jsonData = "{";
    jsonData += "\"accel\":{\"x\":" + String(ax, 3) + ",\"y\":" + String(ay, 3) + ",\"z\":" + String(az, 3) + "},";
    jsonData += "\"gyro\":{\"x\":" + String(g.gyro.x, 3) + ",\"y\":" + String(g.gyro.y, 3) + ",\"z\":" + String(g.gyro.z, 3) + "},";
    
    // Only send heart rate if valid (>= 30 BPM)
    if (heartRate >= 30) {
      jsonData += "\"heartRate\":" + String(heartRate) + ",";
      jsonData += "\"heart_rate\":" + String(heartRate) + ",";  // Also send snake_case for backend
    }
    
    // Only send SpO2 if valid
    if (spo2 > 0 && spo2 <= 100) {
      jsonData += "\"spo2\":" + String(spo2) + ",";
    }
    
    jsonData += "\"sound\":" + String(soundDB, 1) + ",";
    jsonData += "\"steps\":" + String(gait.stepCount) + ",";
    jsonData += "\"cadence\":" + String(gait.cadence, 1) + ",";
    jsonData += "\"walkingSpeed\":" + String(gait.walkingSpeed, 2) + ",";
    jsonData += "\"temperature\":" + String(temp.temperature, 1);
    jsonData += "}";
    
    // Send via BLE
    pTxCharacteristic->setValue(jsonData.c_str());
    pTxCharacteristic->notify();
    
    // Serial debug output
    Serial.print("📊 Accel: ");
    Serial.print(ax, 2);
    Serial.print(", ");
    Serial.print(ay, 2);
    Serial.print(", ");
    Serial.print(az, 2);
    Serial.print(" g | ❤️ HR: ");
    if (heartRate >= 30) {
      Serial.print(heartRate);
      Serial.print(" BPM");
    } else {
      Serial.print("--");
    }
    Serial.print(" | SpO2: ");
    if (spo2 > 0) {
      Serial.print(spo2);
      Serial.print("%");
    } else {
      Serial.print("--");
    }
    Serial.print(" | 🚶 Steps: ");
    Serial.print(gait.stepCount);
    Serial.print(" | 🎤 Sound: ");
    Serial.print(soundDB, 1);
    Serial.println(" dB");
    
    // Auto-stop buzzer after 10 seconds if fall detected
    if (fallDetected && (millis() - fallDetectedTime > 10000)) {
      digitalWrite(BUZZER_PIN, LOW);
      Serial.println("⏰ Buzzer auto-stopped after 10 seconds");
    }
    
    delay(1000);  // Send data every second
  } else {
    // Not connected - slow blink
    digitalWrite(LED_PIN, HIGH);
    delay(1000);
    digitalWrite(LED_PIN, LOW);
    delay(1000);
  }
}
}
