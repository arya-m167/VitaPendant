# ESP32 Arduino Libraries Required

## Installation Instructions

All libraries can be installed via Arduino IDE Library Manager:
**Tools > Manage Libraries...**

## Required Libraries

### 1. Adafruit MPU6050
- **Name**: Adafruit MPU6050
- **Author**: Adafruit
- **Version**: Latest (2.2.4+)
- **Purpose**: IMU sensor (accelerometer + gyroscope) for fall detection
- **Install**: Search "Adafruit MPU6050" in Library Manager

### 2. Adafruit Unified Sensor
- **Name**: Adafruit Unified Sensor
- **Author**: Adafruit  
- **Version**: Latest (1.1.14+)
- **Purpose**: Required dependency for Adafruit sensors
- **Install**: Automatically installed with Adafruit MPU6050

### 3. MAX30100 (oxullo)
- **Name**: MAX30100lib
- **Author**: oxullo
- **Version**: Latest (1.2.0+)
- **Purpose**: Heart rate and SpO2 sensor (MAX30100)
- **Install**: Search "MAX30100lib" in Library Manager
- **GitHub**: https://github.com/oxullo/Arduino-MAX30100

### 4. ESP32 BLE Arduino
- **Name**: ESP32 BLE Arduino
- **Status**: Built-in (included with ESP32 board package)
- **Purpose**: Bluetooth Low Energy communication
- **Install**: Automatic with ESP32 board support

---

## Hardware Notes

### LM393 Sound Sensor
- **Type**: Analog sound sensor module
- **Connection**: Analog output (A0) → GPIO34 (ESP32 ADC)
- **No library required**: Uses built-in `analogRead()`
- **Output**: Voltage proportional to sound level (converted to dB in code)

---

## Board Setup

### Install ESP32 Board Support

1. Open Arduino IDE
2. Go to **File > Preferences**
3. Add to "Additional Board Manager URLs":
   ```
   https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
   ```
4. Go to **Tools > Board > Boards Manager**
5. Search "ESP32"
6. Install **esp32 by Espressif Systems** (version 2.0.0+)

### Select Your Board

**Tools > Board > ESP32 Arduino > ESP32 Dev Module**
(or select your specific ESP32 variant)

---

## Library Installation Steps

### Method 1: Arduino Library Manager (Recommended)

1. Open Arduino IDE
2. Go to **Tools > Manage Libraries...**
3. For each library:
   - Search library name
   - Click **Install**
   - Wait for completion
   
### Method 2: Manual Installation

1. Download library from GitHub as ZIP
2. Go to **Sketch > Include Library > Add .ZIP Library...**
3. Select downloaded ZIP file

---

## Verification

After installing all libraries, verify by compiling the code:

1. Open `esp32_vitapendant_complete.ino`
2. Click **✓ Verify** button
3. Should comMAX30100_PulseOximeterors

If you see errors like:
```
fatal error: Adafruit_MPU6050.h: No such file or directory
```
→ The library is not installed correctly. Reinstall via Library Manager.

---

## Library Versions Tested

The code has been tested with:
- Adafruit MPU6050: v2.2.6
- Adafruit Unified Sensor: v1.1.14
- MAX30100lib: v1.2.0
- ESP32 Arduino Core: v2.0.14

Newer versions should also work.

---

## Hardware Notes

### MAX30100 Note
If MAX30100 sensor is not detected:
- Code will print warning but continue
- Heart rate will be set to 0 (displayed as "--" in frontend)
- Other features (IMU, steps, sound sensor) will still work

### LM393 Sound Sensor
- Simple analog sensor - very reliable
- Outputs 0-3.3V based on sound level
- No calibration needed (approximate dB conversion in code)
- Digital output (D0) not used - only analog (A0)

### I2C Shared Bus
MPU6050 and MAX30100 share the same I2C bus:
- Both use GPIO8 (SDA) and GPIO9 (SCL)
- No conflicts - both work simultaneously
- I2C clock: 400kHz (fast mode)

---

## Troubleshooting

### "Library not found" error
→ Install library via Library Manager

### "Board not found" error  
→ Install ESP32 board support (see Board Setup section)

### Compilation takes very long
→ Normal for ESP32 (first compile can take 2-3 minutes)

### Upload fails
→ Check USB cable, driver, correct port selected

### Sensor not detected
→ Check wiring, I2C connections, power supply

---

## Quick Start

```bash
# 1. Install Arduino IDE (if not installed)
# DowMAX30100lib (by oxullo)://www.arduino.cc/en/software

# 2. Add ESP32 board support (Preferences → URLs)

# 3. Install libraries via Tools → Manage Libraries:
   - Adafruit MPU6050
   - SparkFun MAX3010x

# 4. Open esp32_vitapendant_complete.ino

# 5. Select Board: ESP32 Dev Module

# 6. Select Port: (your ESP32 serial port)

# 7. Click Upload →

# 8. Open Serial Monitor (115200 baud)

# 9. See sensor data streaming!
```

---

**Ready to Upload!** 🚀

After installing these libraries, your ESP32 is ready to run the complete VitaPendant system.
