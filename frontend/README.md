# VitaPendant Frontend

This is a minimal React + Vite demo that shows how to stream sensor data (mocked) and call the backend `/infer` endpoint.

Install & run

```bash
npm install
npm run dev
```

Notes

- Replace the mock stream in `src/App.jsx` with real Web Bluetooth code that connects to the ESP32 and reads characteristics for each sensor.
- Set `window.EMERGENCY_CONTACT` in the browser console to pre-fill the contact phone for alerts.
