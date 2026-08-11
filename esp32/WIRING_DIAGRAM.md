# VitaPendant ESP32 Wiring Diagram

## Complete Hardware Setup

### Components List
1. ESP32 Dev Module (any variant)
2. MPU6050 IMU (Accelerometer + Gyroscope)
3. MAX30100 Heart Rate & SpO2 Sensor
4. LM393 Sound Sensor Module
5. Active Buzzer (5V or 3.3V compatible)
6. Jumper wires
7. Breadboard (optional)

---

## Wiring Connections

### MPU6050 IMU
```
MPU6050          ESP32
--------         -----
VCC      →       3.3V
GND      →       GND
SDA      →       GPIO8
SCL      →       GPIO9
```

### MAX30100 Heart Rate Sensor
```
MAX30100         ESP32
--------         -----
VIN/VCC  →       3.3V
GND      →       GND
SDA      →       GPIO8 (shared with MPU6050)
SCL      →       GPIO9 (shared with MPU6050)
```

### LM393 Sound Sensor Module
```
LM393            ESP32
--------         -----
VCC      →       3.3V or 5V
GND      →       GND
A0       →       GPIO34 (Analog input)
D0       →       Not connected (we use analog only)
```

### Buzzer
```
Buzzer           ESP32
--------         -----
Positive (+)  →  GPIO25
Negative (-)  →  GND
```

### Built-in LED
```
LED              ESP32
--------         -----
                 GPIO2 (built-in, no connection needed)
```

---

## Schematic Diagram (Text-based)

```
                          ┌─────────────────┐
                          │                 │
                          │     ESP32       │
                          │   Dev Module    │
                          │                 │
         ┌────────────────┤ GPIO8 (SDA)     │
         │        ┌───────┤ GPIO9 (SCL)     │
         │        │       │                 │
         │        │       │ GPIO34 (ADC)◄───┼─── LM393 (A0)
         │        │       │                 │
         │        │       │ GPIO25 ◄────────┼─── Buzzer (+)
         │        │       │                 │
         │        │       │ GPIO2  ─────────┼─── LED (built-in)
         │        │       │                 │
         │        │       │ 3.3V ───────────┼─┬─ MPU6050 (VCC)
         │        │       │                 │ ├─ MAX30100 (VCC)
         │        │       │                 │ └─ LM393 (VCC)
         │        │       │                 │
         │        │       │ GND ────────────┼─┬─ All sensor GND
         │        │       │                 │ └─ Buzzer (-)
         │        │       └─────────────────┘
         │        │
         │        │
    ┌────▼───┐ ┌─▼──────────┐
    │MPU6050 │ │  MAX30100  │
    │  IMU   │ │   Heart    │
    │        │ │   Rate     │
    └────────┘ └────────────┘
```

---

## I2C Bus Configuration

Both MPU6050 and MAX30100 share the same I2C bus:

| Signal | GPIO | Connected To |
|--------|------|--------------|
| SDA | GPIO8 | MPU6050 + MAX30100 |
| SCL | GPIO9 | MPU6050 + MAX30100 |

**I2C Addresses:**
- MPU6050: 0x68 (default)
- MAX30100: 0x57 (default)

No address conflicts - both work simultaneously!

---

## Analog Input

| Signal | GPIO | Connected To | Type |
|--------|------|--------------|------|
| A0 | GPIO34 | LM393 Sound Sensor | Analog (0-3.3V) |

**Note:** GPIO34 is ADC1 channel, ideal for analog readings while WiFi/BLE is active.

---

## Power Requirements

| Component | Voltage | Current (max) |
|-----------|---------|---------------|
| ESP32 | 3.3V / 5V USB | ~250-500mA |
| MPU6050 | 3.3V | ~5mA |
| MAX30100 | 3.3V | ~20-50mA (with LED) |
| LM393 | 3.3-5V | ~5mA |
| Buzzer | 3.3-5V | ~20-30mA |
| **Total** | **~300-600mA** | |

**Power Supply Options:**
- USB cable (5V, 500mA+) - Recommended for development
- LiPo battery (3.7V) with voltage regulator
- Power bank for portable use

---

## Assembly Tips

### 1. Breadboard Layout (Optional)
If using a breadboard:
- Place ESP32 in center
- Group I2C devices on one side (MPU6050, MAX30100)
- Place LM393 near ADC pins
- Buzzer near GPIO output pins

### 2. Wiring Order
1. **Power first**: Connect all VCC and GND
2. **I2C bus**: Wire SDA/SCL to both sensors
3. **Analog**: Connect LM393 A0 to GPIO34
4. **Buzzer**: Connect to GPIO25
5. **Test**: Upload code and check Serial Monitor

### 3. Pull-up Resistors (I2C)
Most MPU6050 and MAX30100 modules have built-in pull-up resistors on SDA/SCL.
- If I2C doesn't work, add external 4.7kΩ resistors:
  - SDA → 4.7kΩ → 3.3V
  - SCL → 4.7kΩ → 3.3V

### 4. Sensor Placement
For wearable pendant:
- **MAX30100**: Must touch skin (finger or wrist)
- **MPU6050**: Should be fixed to body/clothing
- **LM393**: Microphone facing outward
- **Buzzer**: Position for audibility

---

## Testing Each Component

### Test MPU6050
```cpp
// Should print accelerometer and gyro data
sensors_event_t a, g, temp;
mpu.getEvent(&a, &g, &temp);
Serial.print("Accel X: "); Serial.println(a.acceleration.x);
```

### Test MAX30100
```cpp
// Should detect heartbeat when finger placed
pox.update();
int hr = pox.getHeartRate();
Serial.print("Heart Rate: "); Serial.println(hr);
```

### Test LM393
```cpp
// Should vary with sound level
int val = analogRead(34);
Serial.print("Sound: "); Serial.println(val);
// Clap near sensor - value should increase
```

### Test Buzzer
```cpp
// Should beep
digitalWrite(25, HIGH);
delay(500);
digitalWrite(25, LOW);
```

---

## Troubleshooting

### I2C Device Not Found
- Check wiring (SDA/SCL correct?)
- Verify 3.3V power supply
- Try different I2C address scan
- Add pull-up resistors if needed

### MAX30100 Not Detecting Heart Rate
- Ensure finger is fully covering sensor
- Apply firm but gentle pressure
- Keep finger still for 5-10 seconds
- Check LED is lighting up (visible through finger)

### LM393 Always Reads Same Value
- Check if using A0 (analog) not D0 (digital)
- Verify GPIO34 connection
- Adjust sensitivity pot on LM393 module
- Try making loud noise near sensor

### Buzzer Not Working
- Check polarity (+ to GPIO25, - to GND)
- Verify it's an active buzzer (not passive)
- Test with digitalWrite() HIGH/LOW
- Some buzzers need 5V - use level shifter if needed

---

## Safety Notes

⚠️ **Important:**
1. Do not exceed 3.3V on ESP32 GPIO pins
2. Use USB power for initial testing (not battery)
3. Keep sensors away from water
4. Do not short-circuit power pins
5. Add current-limiting resistor for LED if needed

---

## Final Assembly Photo Reference

```
┌─────────────────────────────────────┐
│         VitaPendant Device          │
│                                     │
│  ┌──────┐                           │
│  │ESP32 │  ← Main controller        │
│  └──┬───┘                           │
│     │                               │
│  ┌──▼───┐  ← MPU6050 (motion)      │
│  │ IMU  │                           │
│  └──────┘                           │
│                                     │
│  ┌──────┐  ← MAX30100 (heart)      │
│  │ ❤️    │                           │
│  └──────┘                           │
│                                     │
│  ┌──────┐  ← LM393 (sound)         │
│  │ 🎤   │                           │
│  └──────┘                           │
│                                     │
│  ┌──────┐  ← Buzzer (alert)        │
│  │ 🔊   │                           │
│  └──────┘                           │
└─────────────────────────────────────┘
```

---

## Ready to Upload Code!

Once wiring is complete:
1. Connect ESP32 to computer via USB
2. Open Arduino IDE
3. Load `esp32_vitapendant_complete.ino`
4. Select correct board and port
5. Upload!
6. Open Serial Monitor (115200 baud)
7. Should see sensor initialization messages

**Expected Serial Output:**
```
🚀 VitaPendant Complete System Starting...
🔧 Initializing MPU6050 IMU...
✅ MPU6050 Ready!
❤️  Initializing MAX30100...
✅ MAX30100 Ready!
🎤 Initializing LM393 Sound Sensor...
   Analog reading: 1234
✅ Sound Sensor Ready!
📡 Initializing BLE...
✅ BLE UART Service Started!
📱 Waiting for connection...
   Device name: VitaPendant-ESP32
✨ System Ready! All sensors operational.
```

---

**Happy Building!** 🔧⚡
