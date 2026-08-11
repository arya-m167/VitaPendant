# VitaPendant Testing Guide

## 🎯 Quick Start: Test RIGHT NOW (No Hardware Needed!)

### Step 1: Check Backend
Open a browser and go to: **http://localhost:8000/docs**

✅ **Expected:** You should see FastAPI Swagger documentation with endpoints like `/infer`, `/contacts`, `/emergency-call`

❌ **If not working:**
```bash
# Open PowerShell and run:
cd "c:\Users\User\OneDrive\Desktop\Year 2\VitaPendant\Vitapedant Part 4\backend"
python -m uvicorn app.main:app --reload --host 127.0.0.1 --port 8000

# Wait for: "Application startup complete"
```

### Step 2: Check Frontend
Open a browser and go to: **http://localhost:3000**

✅ **Expected:** You should see the VitaPendant dashboard with:
- Heart rate display (showing "--")
- Step counter
- SpO2 display
- "Connect Device" button
- "Start Demo" button

❌ **If not working:**
```bash
# Open PowerShell and run:
cd "c:\Users\User\OneDrive\Desktop\Year 2\VitaPendant\Vitapedant Part 4\frontend"
npm run dev

# Wait for: "Local: http://localhost:3000/"
```

### Step 3: Test Demo Mode (No Hardware!)

1. Open **http://localhost:3000** in your browser
2. Click **"Start Demo"** button
3. **Wait 3 seconds** - a fall will be simulated

✅ **Expected Results:**
- Heart rate shows 55-85 BPM
- Steps increment
- SpO2 shows 94-99%
- After ~3 seconds: **FALL DETECTED alert!**
- Console shows AI model predictions
- Alert popup appears

📸 **What You Should See:**
```
🤖 AI Models Prediction: [array of model results]
Final decision: FALL DETECTED ⚠️ (confidence: 75-85%)

🚨 FALL DETECTED!
Confidence: 78%
Models used: SisFall_NN, Fuzzy_Logic, Microcontroller, Simple_Heuristic
```

---

## 🔧 Option 2: Test With Real Hardware

### Phase 1: Upload Arduino Code

#### Step 1: Open Arduino IDE
1. Launch Arduino IDE
2. Open file: `esp32/esp32_vitapendant_complete.ino`

#### Step 2: Install Libraries
**Tools > Manage Libraries** - Install these:
- ✅ Adafruit MPU6050
- ✅ Adafruit Unified Sensor
- ✅ MAX30100lib (by oxullo)

#### Step 3: Select Board
**Tools > Board:**
- Select "ESP32 Dev Module" (or your specific ESP32 model)

**Tools > Port:**
- Select your ESP32's COM port (e.g., COM3, COM4)

#### Step 4: Upload
1. Click **→ Upload** button
2. Wait for "Done uploading"

#### Step 5: Check Serial Monitor
1. Open **Tools > Serial Monitor**
2. Set baud rate to **115200**

✅ **Expected Output:**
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

❌ **If you see errors:**
- **"MPU6050 not found"** → Check I2C wiring (SDA=GPIO8, SCL=GPIO9)
- **"MAX30100 not found"** → Check I2C wiring, sensor will continue without it
- **"Compilation error"** → Install missing libraries

---

### Phase 2: Test Sensors Individually

#### Test 1: MPU6050 (Motion Detection)

🧪 **Action:** Move the ESP32 around, tilt it, shake it gently

✅ **Expected Serial Output:**
```
📊 Accel: 0.12g, -0.05g, 1.02g | 🎤 Sound: 45.2 | 🚶 Steps: 0
```

**What to check:**
- Accel values change when you move device
- At rest, Z-axis should be ~1.0g (gravity)

#### Test 2: MAX30100 (Heart Rate)

🧪 **Action:** Place your finger on the MAX30100 sensor
- Press firmly but gently
- Keep finger still for 10 seconds

✅ **Expected Serial Output:**
```
❤️ HR: 72 bpm | SpO2: 97% | 🚶 Steps: 0 | 🎤 Sound: 42.3 dB
```

**What to check:**
- Heart rate shows 30-200 BPM (valid range)
- SpO2 shows 90-100%
- If shows "0" → No finger detected or sensor not working

#### Test 3: LM393 (Sound Sensor)

🧪 **Action:** Make noise near the sensor
- Clap your hands
- Talk loudly
- Tap on table

✅ **Expected Serial Output:**
```
🎤 Sound: 68.5 dB  ← Should increase with noise
```

**What to check:**
- Quiet room: ~30-50 dB
- Normal talking: ~50-70 dB
- Loud clap: ~70-90 dB

#### Test 4: Step Detection

🧪 **Action:** Walk around with ESP32 in your hand or pocket

✅ **Expected Serial Output:**
```
🚶 Step detected! Total: 1
   Cadence: 0 steps/min
🚶 Step detected! Total: 2
   Cadence: 105 steps/min | Speed: 1.2 m/s
```

**What to check:**
- Steps increment as you walk
- Cadence appears after 2+ steps
- Normal walking: 90-120 steps/min

#### Test 5: Buzzer

🧪 **Action:** We'll test this via BLE connection next

---

### Phase 3: Connect to Web App

#### Step 1: Make Sure Sensors Work
Check Serial Monitor shows sensor data streaming

#### Step 2: Open Web App
Go to **http://localhost:3000**

#### Step 3: Connect via Bluetooth
1. Click **"Connect Device"**
2. A Bluetooth pairing dialog appears
3. Select **"VitaPendant-ESP32"**
4. Click **"Pair"**

✅ **Expected:**
- "Connect Device" button changes to "Disconnect Device"
- Dashboard shows "Connected"
- Real-time data starts flowing:
  - Heart rate updates (if finger on sensor)
  - Steps increment as you walk
  - SpO2 shows value

📱 **Serial Monitor Should Show:**
```
✅ Device connected!
📊 Accel: 0.02g, -0.01g, 0.98g | ❤️ HR: 72 bpm | SpO2: 97% | 🚶 Steps: 5 | 🎤 Sound: 45.2 dB
```

---

### Phase 4: Test Fall Detection

#### Test A: Simulate Fall (Safe Drop Test)

🧪 **Action:** 
1. Make sure ESP32 is connected to web app
2. Hold ESP32 ~1 meter above a soft surface (pillow/bed)
3. Drop it (let it free fall)
4. Catch or let it land on soft surface

✅ **Expected:**
1. **Serial Monitor shows:**
   ```
   Received command: FALL_DETECTED
   ⚠️ FALL DETECTED - Activating buzzer!
   ```

2. **Buzzer beeps 5 times** (200ms on, 100ms off)

3. **LED stays on**

4. **Web app shows:**
   - 🚨 Alert popup: "FALL DETECTED!"
   - Confidence: 70-90%
   - Models used: [list of AI models]

5. **Console shows:**
   ```
   🤖 AI Models Prediction:
   - SisFall_NN: FALL (score: 0.891, weight: 35%)
   - Fuzzy_Logic: FALL (score: 0.756, weight: 35%)
   - Microcontroller: FALL (score: 0.623, weight: 20%)
   - Simple_Heuristic: FALL (score: 0.445, weight: 10%)
   Final decision: FALL DETECTED ⚠️
   ```

#### Test B: Normal Movement (Should NOT Trigger)

🧪 **Action:**
- Walk around normally
- Tilt device
- Shake gently
- Put in pocket and move

✅ **Expected:**
- NO buzzer
- NO fall alerts
- Dashboard shows "Safe" status
- Steps increment normally

---

## 🔍 Troubleshooting

### Backend Issues

**Problem:** `http://localhost:8000/docs` doesn't load

**Solutions:**
```bash
# 1. Check if backend is running
# Open PowerShell, run:
cd backend
python -m uvicorn app.main:app --reload --host 127.0.0.1 --port 8000

# 2. Check for errors in console
# Common issues:
# - Missing dependencies: pip install -r requirements.txt
# - Port already in use: Change to --port 8001
# - Python not found: Install Python 3.8+
```

### Frontend Issues

**Problem:** `http://localhost:3000` doesn't load

**Solutions:**
```bash
# 1. Check if frontend is running
cd frontend
npm run dev

# 2. Install dependencies if needed
npm install

# 3. Check for port conflicts
# If port 3000 busy, Vite will suggest alternate port
```

### Hardware Issues

**Problem:** MPU6050 not detected

**Solutions:**
- Check wiring: SDA=GPIO8, SCL=GPIO9
- Verify 3.3V power connection
- Try different I2C address: 0x68 or 0x69
- Test I2C scanner code

**Problem:** MAX30100 not detected

**Solutions:**
- Check wiring: SDA=GPIO8, SCL=GPIO9 (shared with MPU6050)
- Verify 3.3V power
- Sensor is optional - system works without it
- Install MAX30100lib library

**Problem:** No steps detected

**Solutions:**
- Walk normally (not too slow)
- Check MPU6050 is working
- Increase sensitivity: Change `STEP_THRESHOLD` from 1.3 to 1.1 in code
- Hold device steady while walking

**Problem:** Heart rate always shows "--"

**Solutions:**
- Place finger firmly on MAX30100
- Keep finger still for 10 seconds
- Clean sensor surface
- If sensor not present, reading will be 0 (shows as "--")

**Problem:** Buzzer doesn't work

**Solutions:**
- Check buzzer wiring: + to GPIO25, - to GND
- Verify it's an active buzzer (not passive)
- Test manually: `digitalWrite(25, HIGH);`
- Use 5V buzzer with level shifter if needed

### Bluetooth Issues

**Problem:** Can't find "VitaPendant-ESP32" device

**Solutions:**
- Make sure ESP32 code is uploaded and running
- Check Serial Monitor shows "Waiting for connection..."
- Enable Bluetooth on your computer
- Use Chrome/Edge browser (Web Bluetooth support)
- Refresh browser and try again

**Problem:** Connection drops frequently

**Solutions:**
- Keep ESP32 close to computer (< 5 meters)
- Remove obstacles between devices
- Check USB power is stable
- Avoid other Bluetooth devices nearby

---

## ✅ Success Checklist

### Demo Mode (No Hardware)
- [ ] Backend running at http://localhost:8000
- [ ] Frontend running at http://localhost:3000
- [ ] "Start Demo" triggers fall after 3 seconds
- [ ] Alert shows AI model predictions
- [ ] Confidence score displayed

### Hardware Mode
- [ ] ESP32 code uploaded successfully
- [ ] Serial Monitor shows sensor initialization
- [ ] MPU6050 readings change with movement
- [ ] MAX30100 detects heart rate (if sensor present)
- [ ] LM393 sound readings change with noise
- [ ] Steps increment while walking
- [ ] Bluetooth pairing successful
- [ ] Real-time data flows to web app
- [ ] Drop test triggers fall detection
- [ ] Buzzer beeps on fall detection
- [ ] Normal movement does NOT trigger alert

---

## 📊 Test Report Template

Use this to document your testing:

```
# VitaPendant Test Report
Date: _______

## Demo Mode Test
- Backend operational: YES / NO
- Frontend operational: YES / NO
- Fall simulation works: YES / NO
- AI models aggregating: YES / NO
- Confidence scores shown: YES / NO

## Hardware Tests
- ESP32 upload successful: YES / NO
- MPU6050 working: YES / NO
- MAX30100 working: YES / NO / NOT PRESENT
- LM393 working: YES / NO
- Step detection working: YES / NO
- Bluetooth connection: YES / NO
- Real-time data streaming: YES / NO

## Fall Detection Tests
- Drop test triggers alert: YES / NO
- Buzzer activates: YES / NO
- Normal movement safe: YES / NO
- False alarm rate: _______

## Notes:
_______________________________
_______________________________
```

---

## 🎓 Quick Tips

1. **Start Simple:** Test demo mode first, then add hardware
2. **One Sensor at a Time:** Verify each sensor individually
3. **Serial Monitor:** Your best friend for debugging
4. **Check Connections:** 90% of issues are wiring problems
5. **Be Patient:** MAX30100 needs 10 seconds for stable reading

---

## 🚀 Next Steps After Testing

Once everything works:
1. Add emergency contacts in web app
2. Configure Twilio for real calls
3. Calibrate fall detection sensitivity
4. Design wearable enclosure
5. Add backup battery

---

**Ready to test?** Start with Demo Mode right now! 🎉
