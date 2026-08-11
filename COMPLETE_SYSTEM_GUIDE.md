# VitaPendant Complete Fall Detection System

## 🎯 Overview

This is a comprehensive fall detection system that integrates:
- ✅ **3 AI Models** working together to predict falls
- ✅ **Real-time sensor data** from ESP32
- ✅ **Heart rate monitoring** with MAX30100 sensor (display threshold >= 30 BPM)
- ✅ **Advanced gait/step detection** using IMU data
- ✅ **Buzzer alerts** that ONLY trigger on fall detection
- ✅ **Automatic emergency calls** when fall is detected

---

## 🧠 AI Models Integration

### All Models Work Together

The system uses **weighted voting aggregation** where ALL available models contribute to the final decision:

1. **SisFall Neural Network** (35% weight)
   - Deep learning model trained on SisFall dataset
   - Highly accurate for complex fall patterns
   
2. **Fuzzy Logic System** (35% weight)
   - Multi-sensor analysis (accelerometer + sound)
   - Considers danger levels based on acceleration magnitude and sound intensity
   - Best for context-aware detection
   
3. **Microcontroller Algorithm** (20% weight)
   - Threshold-based detection
   - Fast and efficient
   - Good for obvious falls
   
4. **Simple Heuristic** (10% weight)
   - Fallback baseline detector
   - Peak acceleration monitoring

### Decision Algorithm

```
Fall Detected IF:
  - Weighted vote from models > 50% OR
  - Weighted confidence score > 60%
```

All models run simultaneously, and their predictions are combined to make the final decision.

---

## 🔧 Hardware Setup

### ESP32 Connections

#### 1. MPU6050 IMU (Accelerometer + Gyroscope)
- **VCC** → 3.3V
- **GND** → GND
- **SDA** → GPIO8
- **SCL** → GPIO9

#### 2. MAX30100 Heart Rate & SpO2 Sensor
- **VCC** → 3.3V
- **GND** → GND
- **SDA** → GPIO8 (shared I2C bus)
- **SCL** → GPIO9 (shared I2C bus)

#### 3. LM393 Sound Sensor Module
- **VCC** → 3.3V or 5V
- **GND** → GND
- **A0** (Analog Out) → GPIO34 (ADC1)
- **D0** (Digital Out) → Not connected

#### 4. Buzzer
- **Positive** → GPIO25
- **Negative** → GND

#### 5. LED (Built-in)
- GPIO2 (already on ESP32 board)

### Required Arduino Libraries

Install via Arduino Library Manager:
```
- Adafruit MPU6050
- Adafruit Unified Sensor
- MAX30100lib (by oxullo)
- ESP32 BLE Arduino (built-in)
```

---

## 📡 Real-Time Data Flow

### ESP32 → Web App → AI Models → Decision → Alert

```
┌─────────────┐
│   ESP32     │
│  - MPU6050  │ Reads sensors every 1 second
│  - MAX30100 │ ────────────────────┐
│  - LM393    │                     │
└─────────────┘                     ▼
                              ┌──────────┐
                              │   BLE    │
                              │  UART    │
                              └──────────┘
                                    │
                                    ▼
                              ┌──────────┐
                              │ Frontend │
                              │ Web App  │
                              └──────────┘
                                    │
                                    ▼
                              ┌──────────────┐
                              │   Backend    │
                              │   FastAPI    │
                              └──────────────┘
                                    │
                    ┌───────────────┼───────────────┐
                    ▼               ▼               ▼
              ┌──────────┐    ┌──────────┐   ┌──────────┐
              │ SisFall  │    │  Fuzzy   │   │  Micro   │
              │ Neural   │    │  Logic   │   │controller│
              │ Network  │    │  System  │   │Algorithm │
              └──────────┘    └──────────┘   └──────────┘
                    │               │               │
                    └───────────────┼───────────────┘
                                    ▼
                          ┌──────────────────┐
                          │ Weighted Voting  │
                          │   Aggregation    │
                          └──────────────────┘
                                    │
                    ┌───────────────┴───────────────┐
                    ▼                               ▼
            Fall Detected?                    No Fall (Safe)
                    │
        ┌───────────┼───────────┐
        ▼           ▼           ▼
    Emergency    Buzzer     Frontend
      Call       Alert       Alert
```

---

## 📊 Sensor Data Collected

### Accelerometer (MPU6050)
- **X, Y, Z acceleration** in g-force
- Used by all AI models for fall detection

### Gyroscope (MPU6050)
- **X, Y, Z angular velocity** in rad/s
- Detects rapid rotation during falls

### Heart Rate (MAX30100)
- **BPM (Beats Per Minute)**
- **Display rule**: Only shown if >= 30 BPM (valid finger detection)
- Range: 30-200 BPM

### SpO2 (MAX30100)
- **Blood oxygen saturation** percentage
- Range: 90-100%

### Sound Level (LM393 Sound Sensor)
- **Decibels (dB)** for fuzzy logic model
- Analog voltage converted to approximate dB scale
- Helps detect impact sounds during falls

### Gait Analysis (Advanced Step Detection)
- **Step count** - total steps accumulated
- **Cadence** - steps per minute
- **Walking speed** - meters per second
- **Stride length** - estimated from cadence

---

## 🚨 Fall Detection & Alert System

### When Fall is Detected

1. **AI Models Aggregate Decision**
   - All 3+ models run simultaneously
   - Weighted voting determines fall vs. safe
   
2. **Buzzer Activates (ESP32)**
   - Loud pulsing pattern (5 bursts)
   - LED stays on to indicate fall state
   - Auto-stops after 10 seconds
   
3. **Emergency Call Placed**
   - Calls first emergency contact
   - Uses Twilio voice API
   - Message includes confidence level
   
4. **Frontend Alert**
   - Visual alert on dashboard
   - Shows confidence percentage
   - Lists which models detected fall
   - Records event in history

### Buzzer Behavior

✅ **ONLY activates when fall is detected by AI models**
- Does NOT buzz on normal movement
- Does NOT buzz on high heart rate
- Does NOT buzz on step detection
- ONLY buzzes when `fall: true` from aggregated AI decision

---

## 💓 Heart Rate Display Logic

### Rule: Show Heart Rate ONLY if >= 30 BPM

**Why 30 BPM threshold?**
- Valid heart rate readings occur when finger is properly placed on MAX30100
- Invalid/no readings show as 0-20 BPM
- 30 BPM ensures we only display actual heart beats

### Display Behavior

```javascript
if (heartRate >= 30) {
  display(heartRate + " BPM")
} else {
  display("--")  // No valid reading
}
```

### Making Heart Rate More Sensitive

The MAX30100 sensor configuration in the ESP32 code:
```cpp
pox.setIRLedCurrent(MAX30100_LED_CURR_7_6MA);  // Lower current for sensitivity
// Library handles automatic gain control
```

To increase sensitivity:
1. Ensure finger is pressed firmly but not too hard
2. Position finger over center of sensor
3. Keep finger still during reading
4. Clean sensor surface regularly

---

## 🚶 Gait & Step Detection

### Advanced Algorithm

The system uses **multi-factor gait analysis**:

1. **Vertical Acceleration Peaks**
   - Detects impact when foot hits ground
   - Threshold: > 1.3g acceleration

2. **Step Timing**
   - Minimum interval: 200ms (max 300 steps/min)
   - Maximum interval: 2000ms (filters non-walking movements)

3. **Noise Reduction**
   - 5-sample moving average
   - Filters vibrations and false positives

4. **Gait Metrics**
   - **Cadence**: Steps per minute
   - **Stride Length**: Estimated from cadence (0.43 + 0.005 × cadence meters)
   - **Walking Speed**: (stride × cadence) / 60 m/s

### Step Detection Output

```
🚶 Step detected! Total: 42
   Cadence: 105 steps/min
   Speed: 1.2 m/s
```

---

## 🔌 Running the System

### 1. Backend (Python/FastAPI)

```bash
cd backend
pip install -r requirements.txt
python -m uvicorn app.main:app --reload --host 127.0.0.1 --port 8000
```

Backend runs at: http://localhost:8000
API docs: http://localhost:8000/docs

### 2. Frontend (Vite/React)

```bash
cd frontend
npm install
npm run dev
```

Frontend runs at: http://localhost:3000

### 3. ESP32 (Arduino)

1. Open `esp32/esp32_vitapendant_complete.ino` in Arduino IDE
2. Install required libraries (see Hardware Setup section)
3. Select board: **ESP32 Dev Module** (or your specific ESP32 board)
4. Upload to ESP32
5. Open Serial Monitor (115200 baud) to see sensor data

### 4. Connect to Web App

1. Open frontend at http://localhost:3000
2. Click **"Connect Device"**
3. Select **"VitaPendant-ESP32"** from Bluetooth devices
4. Real-time data will start flowing

---

## 🧪 Testing Fall Detection

### Demo Mode (No Hardware)

1. Click **"Start Demo"** on dashboard
2. System simulates sensor data
3. Fall triggered automatically after 3 seconds
4. Observe all 3 AI models making predictions

### Real Hardware Test

1. Connect ESP32 with all sensors
2. Start backend and frontend
3. Connect via Bluetooth
4. Simulate fall:
   - Quickly drop device from ~1 meter
   - Should detect high acceleration
   - All AI models will analyze
   - Buzzer will activate if fall detected
   - Emergency call will be placed

---

## 📝 Model Weights & Tuning

### Current Weights

```python
SisFall NN:        35%  # Neural Network
Fuzzy Logic:       35%  # Multi-sensor
Microcontroller:   20%  # Threshold-based
Simple Heuristic:  10%  # Fallback
```

### Adjusting Sensitivity

To make detection **more sensitive** (fewer missed falls):
- Decrease fall threshold in model_wrapper.py:
  ```python
  final_fall = fall_weight > 0.4 or weighted_score > 0.5
  ```

To make detection **less sensitive** (fewer false alarms):
- Increase fall threshold:
  ```python
  final_fall = fall_weight > 0.6 or weighted_score > 0.7
  ```

---

## 🔧 Troubleshooting

### Heart Rate Shows "--"

✅ **Solution:**
1. Ensure finger is on MAX30100 sensor
2. Apply firm but gentle pressure
3. Keep finger still for 5-10 seconds
4. Check I2C connections (SDA/SCL)
5. Verify sensor is detected in Serial Monitor

### No Steps Detected

✅ **Solution:**
1. Check MPU6050 connections
2. Ensure device is worn/moving
3. Walk normally (not too slow)
4. Verify step threshold (1.3g) is appropriate
5. Check Serial Monitor for acceleration values

### Buzzer Always On/Never On

✅ **Solution:**
- **Always On**: Check for fall detection false positives, adjust sensitivity
- **Never On**: Verify GPIO25 connection, check model predictions in console

### AI Models Not Running

✅ **Solution:**
1. Check backend console for model loading errors
2. Verify model directories exist in `backend/models/`
3. Ensure adapter_shim.py files are present
4. Check Python dependencies installed

---

## 📱 Emergency Call Setup

### Twilio Configuration

Set environment variables:
```bash
export TWILIO_ACCOUNT_SID="your_account_sid"
export TWILIO_AUTH_TOKEN="your_auth_token"
export TWILIO_PHONE_NUMBER="+1234567890"
```

Or add to `.env` file in backend directory.

### Adding Emergency Contacts

1. Navigate to **Contacts** page
2. Click **"Add Contact"**
3. First contact in list receives emergency calls

---

## 🎉 System Features Summary

✅ **Multi-Model AI**: All 3 models work together
✅ **Real Heart Rate**: MAX30100 with 30 BPM threshold
✅ **Advanced Gait**: Cadence, speed, stride analysis
✅ **Smart Buzzer**: Only on fall detection
✅ **Auto Emergency**: Calls placed automatically
✅ **BLE Communication**: Real-time data streaming
✅ **Web Dashboard**: Live monitoring
✅ **History Logging**: All events saved
✅ **Confidence Scores**: Know how certain the detection is

---

## 📌 Key Improvements Made

1. ✅ All AI models now work together (not just first available)
2. ✅ Heart rate only displays when >= 30 BPM (valid readings)
3. ✅ Advanced gait detection with cadence and walking speed
4. ✅ Buzzer ONLY triggers on fall detection
5. ✅ ESP32 code includes MAX30100 heart rate sensor and LM393 sound sensor
6. ✅ Weighted voting system for accurate fall prediction
7. ✅ Detailed model analytics in frontend
8. ✅ Automatic emergency calls with confidence info

---

## 📚 Additional Resources

- **FastAPI Docs**: https://fastapi.tiangolo.com/
- **MAX30100 Library**: https://github.com/oxullo/Arduino-MAX30100
- **MPU6050 Guide**: https://learn.adafruit.com/mpu6050-6-dof-accelerometer-and-gyro
- **Web Bluetooth API**: https://developer.mozilla.org/en-US/docs/Web/API/Web_Bluetooth_API

---

**VitaPendant** - Complete Fall Detection System
*Protecting lives with intelligent multi-sensor AI technology* 🛡️
