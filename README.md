# VitaPendant

A wearable fall-detection system for elderly and at-risk users. VitaPendant combines an ESP32-based sensor pendant with a multi-model AI backend and a real-time web dashboard to detect falls, monitor vitals, and automatically alert emergency contacts. 

## Overview

VitaPendant continuously tracks motion, heart rate, SpO2, and ambient sound through a wearable ESP32 device. Sensor data streams over Bluetooth Low Energy (BLE) to a web dashboard, which forwards it to a FastAPI backend. There, **multiple AI models run simultaneously** and their predictions are combined through weighted voting to decide whether a fall has occurred. If a fall is detected, the pendant's buzzer activates and an emergency call is placed automatically via Twilio.

## The Problem

Falls are one of the most serious health risks facing Hong Kong's elderly population. Elderly Health Centre data from 2023 found that about 15.7% of community-dwelling elders aged 65 and above had fallen at least once in the past year, with roughly one in ten of those falls resulting in a fracture. The financial toll is significant too, one study estimated that elderly fallers generate over HK$500 million a year in extra public healthcare costs compared to non-fallers, from additional hospital visits and admissions.

The danger is often not the fall itself but what happens afterward: an elder living alone can be left injured and unable to reach a phone, with help arriving too late. Many falls also go unreported, since older adults may fear hospitalization or simply forget to mention them, making early intervention even harder.

VitaPendant addresses this by closing the gap between the moment a fall happens and the moment help is called. Instead of relying on the wearer to press a button or call for help, something an injured or disoriented person may not be able to do,  the pendant continuously monitors motion and vitals, uses multiple AI models to confirm a fall has actually occurred (reducing false alarms), and automatically places an emergency call, so a caregiver or family member is notified within seconds rather than hours.

## Features

- **Multi-model AI fall detection** — a SisFall neural network, a fuzzy logic system, a threshold-based microcontroller algorithm, and a simple heuristic model all vote together (weighted 35% / 35% / 20% / 10%) on whether a fall occurred
- **Real-time vitals** — heart rate and SpO2 via a MAX30100 sensor (heart rate only displayed at ≥30 BPM to filter out invalid readings)
- **Motion & gait analysis** — step counting, cadence, stride length, and walking speed from an MPU6050 IMU
- **Ambient sound sensing** — an LM393 sound sensor feeds impact-sound data into the fuzzy logic model
- **Smart buzzer alerts** — the pendant's buzzer only activates on an AI-confirmed fall, not on movement or vitals alone
- **Automatic emergency calls** — Twilio places a voice call to your first saved emergency contact when a fall is detected
- **Web dashboard** — live sensor readouts, Bluetooth device pairing, contact management, and event history
- **Demo mode** — simulate a full fall-detection cycle in the browser with no hardware required

## Tech Stack
Layer	Technology
Firmware	ESP32 (Arduino), BLE UART, MPU6050, MAX30100, LM393
Backend	Python, FastAPI, SQLAlchemy, SQLite, Twilio
Frontend	React, Vite, Web Bluetooth API
Project Structure
VitaPendant/
├── backend/          # FastAPI server, AI models, database
├── frontend/         # React + Vite web dashboard
├── esp32/            # Arduino firmware for the pendant
└── docs/             # Additional guides (hardware, testing, database, emergency calls)
Hardware

This project was built and tested with a physical VitaPendant device, an ESP32-S3 wired to the MPU6050, MAX30100, and LM393 sensors described above. You don't need that hardware to try VitaPendant out, though:

No hardware? Use Demo Mode (see Getting Started) — the web app simulates sensor data and walks through a full fall-detection cycle, no ESP32 required.
Want to build your own? Wire an ESP32-S3 to an MPU6050, a MAX30100, and an LM393 sound sensor following the pin mapping in COMPLETE_SYSTEM_GUIDE.md, then flash it with the firmware in esp32/esp32_vitapendant_complete.ino. All the code needed to reproduce the original device is included in this repo — see Run with real hardware for setup steps.

## Getting Started
To run the web app on your local device, follow the steps mentioned below: 
### Prerequisites

- [Node.js](https://nodejs.org/) (for the frontend)
- [Python 3.8+](https://www.python.org/) (for the backend)
- [Arduino IDE](https://www.arduino.cc/en/software) (only needed for real hardware)

### 1. Backend

```bash
cd backend
python -m venv .venv
source .venv/bin/activate       # Windows: .venv\Scripts\activate
pip install -r requirements.txt
python -m uvicorn app.main:app --reload --host 127.0.0.1 --port 8000
```

Backend runs at `http://localhost:8000` — API docs available at `http://localhost:8000/docs`.

### 2. Frontend

```bash
cd frontend
npm install
npm run build
npm run dev
```

Frontend runs at `http://localhost:3000`.

> **Note:** running `npm run build` before `npm run dev` was needed to get the dev server working correctly in this project setup.

### 3. Try it without hardware (Demo Mode)

1. Open `http://localhost:3000`
2. Click **Start Demo**
3. Wait ~3 seconds — a fall will be simulated, and you'll see all AI models vote on the outcome in the browser console and dashboard.

### 4. Run with real hardware (optional)

1. Open `esp32/esp32_vitapendant_complete.ino` in Arduino IDE
2. Install the required libraries: `Adafruit MPU6050`, `Adafruit Unified Sensor`, `MAX30100lib`
3. Select **ESP32 Dev Module** as the board and your device's port
4. Upload the sketch, then open the Serial Monitor at 115200 baud to confirm sensors initialize
5. On the web dashboard, click **Connect Device** and pair with `VitaPendant-ESP32` over Bluetooth

See `HARDWARE_TESTING_GUIDE.md` for detailed wiring and drop-test instructions.

## Emergency Call Setup (optional)

To enable automatic emergency calls, add Twilio credentials to a `.env` file in `backend/`:

```
TWILIO_ACCOUNT_SID=your_account_sid
TWILIO_AUTH_TOKEN=your_auth_token
TWILIO_PHONE_NUMBER=your_twilio_number
```

See `EMERGENCY_CALLS_SETUP.md` for full setup instructions.

## Documentation

- `COMPLETE_SYSTEM_GUIDE.md` — full system architecture and data flow
- `HARDWARE_TESTING_GUIDE.md` — wiring, sensor tests, and fall-drop testing
- `TESTING_GUIDE.md` — quick-start testing for both demo mode and hardware
- `DATABASE_README.md` — database schema and API endpoints
- `EMERGENCY_CALLS_SETUP.md` — Twilio configuration for emergency calls
- `IMPLEMENTATION_SUMMARY.md` — summary of implemented features

## How Fall Detection Works

All AI models analyze incoming sensor data simultaneously. Their outputs are combined using weighted voting:

```
Fall Detected IF:
  weighted vote > 50%   OR
  weighted confidence score > 60%
```


This multi-model approach is more robust than relying on a single detection method, reducing both missed falls and false alarms.

## Contributors
Arya Anil Munde 

Janhavi Munot 

Fun fact: This project placed as first runner-up at The AI Applications and Innovations Contest 2026 at the Hong Kong Polytechnic University! 
