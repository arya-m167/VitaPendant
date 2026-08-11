#include <Arduino.h>
#include <Wire.h>

#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <MAX30105.h>

// Pin map
static const int PIN_I2C_SDA = 9;
static const int PIN_I2C_SCL = 8;
static const int PIN_MIC_OUT = 5;
static const int PIN_BUZZER = 4;

Adafruit_MPU6050 mpu;
MAX30105 max3010x;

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

void setup() {
  Serial.begin(115200);
  delay(200);

  pinMode(PIN_MIC_OUT, INPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);

  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  scanI2C();

  bool mpuOk = mpu.begin();
  bool maxOk = max3010x.begin(Wire, I2C_SPEED_FAST);

  Serial.print("MPU6050: ");
  Serial.println(mpuOk ? "OK" : "FAIL");
  Serial.print("MAX30102: ");
  Serial.println(maxOk ? "OK" : "FAIL");

  if (mpuOk) {
    mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
    mpu.setGyroRange(MPU6050_RANGE_500_DEG);
    mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
  }

  if (maxOk) {
    max3010x.setup(0x1F, 4, 2, 100, 411, 4096);
    max3010x.setPulseAmplitudeRed(0x1F);
    max3010x.setPulseAmplitudeIR(0x1F);
  }

  Serial.println("Type FALL:1 or FALL:0 in Serial Monitor to test buzzer.");
}

void loop() {
  // Keep buzzer off unless a fall command is received.
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd == "FALL:1") {
      digitalWrite(PIN_BUZZER, HIGH);
      Serial.println("Buzzer ON");
    } else if (cmd == "FALL:0") {
      digitalWrite(PIN_BUZZER, LOW);
      Serial.println("Buzzer OFF");
    }
  }

  // Read and print a small sample for sanity.
  sensors_event_t a, g, t;
  mpu.getEvent(&a, &g, &t);
  uint32_t ir = max3010x.getIR();
  uint32_t red = max3010x.getRed();
  int mic = digitalRead(PIN_MIC_OUT);

  Serial.print("ax="); Serial.print(a.acceleration.x, 3);
  Serial.print(" ay="); Serial.print(a.acceleration.y, 3);
  Serial.print(" az="); Serial.print(a.acceleration.z, 3);
  Serial.print(" ir="); Serial.print(ir);
  Serial.print(" red="); Serial.print(red);
  Serial.print(" mic="); Serial.println(mic);

  delay(500);
}
