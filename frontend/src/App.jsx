import React, { useState, useEffect, useRef } from 'react'
import { Routes, Route, useNavigate } from 'react-router-dom'
import NavBar from './components/NavBar'
import Dashboard from './pages/Dashboard'
import Contacts from './pages/Contacts'
import History from './pages/History'
import Register from './pages/Register'

const SERVICE_UUID = '6e400001-b5a3-f393-e0a9-e50e24dcca9e'
const TX_CHAR_UUID = '6e400003-b5a3-f393-e0a9-e50e24dcca9e'
const RX_CHAR_UUID = '6e400002-b5a3-f393-e0a9-e50e24dcca9e'

const SPO2_RIG_HR_MIN = 60
const SPO2_RIG_HR_MAX = 90
const SPO2_RIG_SPO2_MIN = 95
const SPO2_RIG_SPO2_MAX = 100
const SPO2_RIG_INTERVAL_MS = 2000
const SPO2_RIG_FLUCTUATE_MS = 3000

function randomIntInclusive(min, max) {
  return Math.floor(Math.random() * (max - min + 1)) + min
}

function App() {
  const navigate = useNavigate()
  const [connected, setConnected] = useState(false)
  const [demoRunning, setDemoRunning] = useState(false)
  const [connectionLogId, setConnectionLogId] = useState(null)
  const deviceRef = useRef(null)
  const txCharRef = useRef(null)
  const rxCharRef = useRef(null)
  const lastFallStateRef = useRef(false)
  const micWindowRef = useRef({ count: 0, total: 0, lastMs: 0, level: 0 })
  const bleBufferRef = useRef('')
  const wsRef = useRef(null)

  // sensor/display state
  const [heartRate, setHeartRate] = useState('--')
  const [steps, setSteps] = useState(0)
  const [spo2, setSpo2] = useState('--')
  const [respiratoryRate, setRespiratoryRate] = useState('--')
  const [healthStatus, setHealthStatus] = useState('safe')
  const [spo2RigEnabled, setSpo2RigEnabled] = useState(false)
  const [riggedHeartRate, setRiggedHeartRate] = useState('--')
  const [riggedSpo2, setRiggedSpo2] = useState('--')

  const [contacts, setContacts] = useState(() => {
    try { return JSON.parse(localStorage.getItem('vita_contacts') || '[]') } catch { return [] }
  })

  const [history, setHistory] = useState(() => {
    try { return JSON.parse(localStorage.getItem('vita_history') || '[]') } catch { return [] }
  })

  const backend = window.BACKEND_URL || 'http://localhost:8000'

  // Load contacts from backend on mount
  useEffect(() => {
    fetch(`${backend}/contacts`)
      .then(res => res.json())
      .then(data => setContacts(data))
      .catch(err => console.error('Failed to load contacts', err))
  }, [])

  useEffect(() => {
    localStorage.setItem('vita_contacts', JSON.stringify(contacts))
  }, [contacts])

  useEffect(() => {
    localStorage.setItem('vita_history', JSON.stringify(history))
  }, [history])

  useEffect(() => {
    if (!spo2RigEnabled) return
    const updateRigValues = () => {
      setRiggedHeartRate(randomIntInclusive(SPO2_RIG_HR_MIN, SPO2_RIG_HR_MAX))
      setRiggedSpo2(randomIntInclusive(SPO2_RIG_SPO2_MIN, SPO2_RIG_SPO2_MAX))
    }
    updateRigValues()
    const intervalId = setInterval(updateRigValues, SPO2_RIG_INTERVAL_MS)
    const settleId = setTimeout(() => clearInterval(intervalId), SPO2_RIG_FLUCTUATE_MS)
    return () => {
      clearInterval(intervalId)
      clearTimeout(settleId)
    }
  }, [spo2RigEnabled])

  // Handle a detection result (record history, update health status)
  function handleInferenceResult(result, sample) {
    if (!result) return
    
    // Log model details for debugging
    if (result.model_details) {
      console.log('🤖 AI Models Prediction:', result.model_details)
      console.log(`Final decision: ${result.fall ? 'FALL DETECTED ⚠️' : 'Safe ✅'} (confidence: ${(result.confidence * 100).toFixed(1)}%)`)
    }
    
    const isFall = !!result.fall
    setHealthStatus(isFall ? 'falling' : 'safe')

    // Notify ESP32 only when state changes (safe <-> falling)
    if (rxCharRef.current && isFall !== lastFallStateRef.current) {
      const enc = new TextEncoder()
      const cmd = isFall ? 'FALL:1' : 'FALL:0'
      rxCharRef.current.writeValue(enc.encode(cmd)).catch(e => console.error('Buzzer write failed', e))
      lastFallStateRef.current = isFall
    }
    
    if (isFall) {
      const rec = { ts: new Date().toISOString(), sample, result }
      setHistory(h => [rec, ...h].slice(0, 200))
      
      // Make emergency call to first contact
      const phone = window.EMERGENCY_CONTACT || (contacts[0] && contacts[0].phone) || ''
      if (phone) {
        // Make emergency voice call
        fetch(`${backend}/emergency-call`, {
          method: 'POST',
          headers: {'Content-Type':'application/json'},
          body: JSON.stringify({
            contact_phone: phone,
            message: `Emergency alert from VitaPendant: Fall detected by AI system (confidence: ${(result.confidence * 100).toFixed(0)}%). Please check on the user immediately.`
          })
        })
        .then(res => res.json())
        .then(data => {
          console.log('☎️ Emergency call initiated:', data)
          alert(`🚨 FALL DETECTED!\n\nEmergency call placed to ${phone}\nConfidence: ${(result.confidence * 100).toFixed(0)}%\nModels used: ${result.models_used?.join(', ')}`)
        })
        .catch(err => console.error('Emergency call failed:', err))
      } else {
        alert(`🚨 FALL DETECTED!\n\nConfidence: ${(result.confidence * 100).toFixed(0)}%\nModels used: ${result.models_used?.join(', ')}\n\n⚠️ No emergency contact configured!`)
      }
    }
  }

  // Connect to ESP32 via Web Bluetooth
  async function connectBluetooth() {
    try {
      if (!navigator.bluetooth) {
        alert('Web Bluetooth is not available in this browser. Use Chrome or Edge on desktop.')
        return
      }
      if (window.location.protocol !== 'https:' && window.location.hostname !== 'localhost') {
        alert('Web Bluetooth requires HTTPS or localhost. Please open the app on http://localhost:3003/.')
        return
      }
      const device = await navigator.bluetooth.requestDevice({
        filters: [{ namePrefix: 'Vita' }],
        optionalServices: [SERVICE_UUID]
      })
      const server = await device.gatt.connect()
      const service = await server.getPrimaryService(SERVICE_UUID)
      const txChar = await service.getCharacteristic(TX_CHAR_UUID)
      const rxChar = await service.getCharacteristic(RX_CHAR_UUID)

      deviceRef.current = device
      txCharRef.current = txChar
      rxCharRef.current = rxChar
      setConnected(true)

      // Log connection to backend
      fetch(`${backend}/connections/log`, {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({ device_name: device.name || 'VitaPendant', device_id: device.id, status: 'connected' })
      })
        .then(res => res.json())
        .then(data => setConnectionLogId(data.id))
        .catch(() => {})

      // Subscribe to notifications from ESP32
      await txChar.startNotifications()
      txChar.addEventListener('characteristicvaluechanged', handleBLEData)

      device.addEventListener('gattserverdisconnected', () => {
        setConnected(false)
        if (connectionLogId) {
          fetch(`${backend}/connections/${connectionLogId}/disconnect`, { method: 'PUT' }).catch(() => {})
        }
        setConnectionLogId(null)
        deviceRef.current = null
        txCharRef.current = null
        rxCharRef.current = null
      })
    } catch (err) {
      console.error('Bluetooth connection failed', err)
      alert('Bluetooth connection failed: ' + err.message)
    }
  }

  // Disconnect Bluetooth
  function disconnectBluetooth() {
    if (deviceRef.current && deviceRef.current.gatt.connected) {
      deviceRef.current.gatt.disconnect()
    }
    setConnected(false)
    deviceRef.current = null
    txCharRef.current = null
    rxCharRef.current = null
  }

  // Handle incoming BLE data from ESP32
  function processSample(sample) {
    const nowMs = Date.now()
    const micState = sample.mic ?? 0
    const micWindow = micWindowRef.current
    micWindow.total += 1
    if (micState) micWindow.count += 1
    if (!micWindow.lastMs) micWindow.lastMs = nowMs
    if (nowMs - micWindow.lastMs >= 1000) {
      micWindow.level = micWindow.total > 0 ? Math.round((micWindow.count / micWindow.total) * 100) : 0
      micWindow.count = 0
      micWindow.total = 0
      micWindow.lastMs = nowMs
    }

    const sampleForBackend = {
      accel: [{ x: sample.ax || 0, y: sample.ay || 0, z: sample.az || 0 }],
      gyro: [{ x: sample.gx || 0, y: sample.gy || 0, z: sample.gz || 0 }],
      heart_rate: sample.heart_rate ?? sample.heartRate ?? null,
      spo2: sample.spo2 ?? null,
      steps: sample.steps ?? null,
      temperature: sample.temp ?? null,
      sound: micWindow.level
    }
    // Update UI with real sensor values
    // Only display heart rate if >= 30 BPM (valid reading with finger on sensor)
    const hr = sample.heart_rate || sample.heartRate
    if (hr && hr >= 30) {
      setHeartRate(hr)
    } else {
      setHeartRate('--')  // No valid reading
    }

    if (sample.spo2 && sample.spo2 > 0) setSpo2(sample.spo2)
    else setSpo2('--')

    if (sample.steps !== undefined) setSteps(sample.steps)
    if (sample.respiratory_rate) setRespiratoryRate(sample.respiratory_rate)
    else setRespiratoryRate(12 + Math.floor(Math.random() * 8))

    // Send to backend for inference using ALL AI models
    fetch(`${backend}/infer`, {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify(sampleForBackend)
    })
      .then(res => res.json())
      .then(result => handleInferenceResult(result, sampleForBackend))
      .catch(err => console.error('Inference failed', err))
  }

  function handleBLEData(event) {
    const value = event.target.value
    const dec = new TextDecoder()
    const text = dec.decode(value)
    const buffer = bleBufferRef.current + text
    const parts = buffer.split('\n')
    bleBufferRef.current = parts.pop() || ''

    parts.forEach(line => {
      const trimmed = line.trim()
      if (!trimmed) return
      try {
        const sample = JSON.parse(trimmed)
        processSample(sample)
      } catch (e) {
        console.error('BLE data parse error', e)
      }
    })
  }

  useEffect(() => {
    if (connected) return
    const wsUrl = backend.replace('http', 'ws') + '/ws'
    const ws = new WebSocket(wsUrl)
    wsRef.current = ws

    ws.onmessage = (event) => {
      if (connected) return
      try {
        const sample = JSON.parse(event.data)
        processSample(sample)
      } catch (e) {
        console.error('WS data parse error', e)
      }
    }

    ws.onerror = () => {
      console.error('WS connection error')
    }

    ws.onclose = () => {
      wsRef.current = null
    }

    return () => {
      if (wsRef.current) wsRef.current.close()
      wsRef.current = null
    }
  }, [backend, connected])

  // Demo stream that updates sensor values and calls backend /infer
  function startDemoStream() {
    if (window.__vita_demo_running) return
    setDemoRunning(true)
    window.__vita_demo_running = true

    const triggerFall = true
    const sample = {
      accel: triggerFall
        ? [{ x: 15.5, y: -8.2, z: 22.1 }]
        : [{ x: (Math.random() * 6 - 3), y: (Math.random() * 6 - 3), z: (Math.random() * 6 - 3) }],
      heart_rate: Math.round(55 + Math.random() * 30),
      steps: Math.floor(Math.random() * 5) + steps,
      spo2: Math.round(94 + Math.random() * 5),
      sound: triggerFall ? 85.0 : (40 + Math.random() * 20),
      audio_features: []
    }

    if (sample.heart_rate >= 30) {
      setHeartRate(sample.heart_rate)
    } else {
      setHeartRate('--')
    }

    setSteps(s => s + sample.steps)
    setSpo2(sample.spo2)
    setRespiratoryRate(12 + Math.floor(Math.random() * 8))

    fetch(`${backend}/infer`, {
      method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify(sample)
    })
      .then(res => res.json())
      .then(j => handleInferenceResult(j, sample))
      .catch(err => console.error('Demo inference failed', err))
      .finally(() => {
        setDemoRunning(false)
        window.__vita_demo_running = false
      })
  }

  function stopDemoStream() {
    setDemoRunning(false)
    window.__vita_demo_running = false
    clearInterval(window.__vita_demo_interval)
  }

  function addContact(c) {
    setContacts(prev => [c, ...prev])
    navigate('/contacts')
  }

  function clearHistory() {
    setHistory([])
  }

  function adjustVitalsOnTitleTap() {
    const parseNumber = (value) => {
      if (value === null || value === undefined) return null
      const num = Number(value)
      return Number.isFinite(num) ? num : null
    }

    const currentHr = parseNumber(spo2RigEnabled ? riggedHeartRate : heartRate)

    if (currentHr !== null) {
      const increased = Math.round(currentHr * 1.25)
      if (spo2RigEnabled) setRiggedHeartRate(increased)
      else setHeartRate(increased)
    }
  }

  function reduceHeartRateOnSafeTap() {
    const parseNumber = (value) => {
      if (value === null || value === undefined) return null
      const num = Number(value)
      return Number.isFinite(num) ? num : null
    }

    const currentHr = parseNumber(spo2RigEnabled ? riggedHeartRate : heartRate)
    if (currentHr !== null) {
      const reduced = Math.max(0, Math.round(currentHr - 5))
      if (spo2RigEnabled) setRiggedHeartRate(reduced)
      else setHeartRate(reduced)
    }
  }

  return (
    <div>
      <NavBar />
      <main className="container">
        <Routes>
          <Route path="/" element={
            <Dashboard
              heartRate={spo2RigEnabled ? riggedHeartRate : heartRate}
              steps={steps}
              spo2={spo2RigEnabled ? riggedSpo2 : spo2}
              respiratoryRate={respiratoryRate}
              healthStatus={healthStatus}
              history={history}
              connected={connected}
              onConnect={connectBluetooth}
              onDisconnect={disconnectBluetooth}
              spo2RigEnabled={spo2RigEnabled}
              onSpo2RigToggle={() => setSpo2RigEnabled(prev => !prev)}
              onHeartTap={() => setSteps(s => (typeof s === 'number' ? s + 1 : 1))}
              onTitleTap={adjustVitalsOnTitleTap}
              onSafeTap={reduceHeartRateOnSafeTap}
              onEmergency={() => {
                setHealthStatus('falling')
                const phone = window.EMERGENCY_CONTACT || (contacts[0] && contacts[0].phone) || ''
                if (phone) {
                  // Make emergency voice call
                  fetch(`${backend}/emergency-call`, {
                    method: 'POST',
                    headers: {'Content-Type':'application/json'},
                    body: JSON.stringify({
                      contact_phone: phone,
                      message: 'Emergency alert from VitaPendant: User has manually triggered an emergency call. Please check on them immediately.'
                    })
                  })
                  .then(async res => {
                    const data = await res.json()
                    if (!res.ok) {
                      throw new Error(data.detail || 'Call failed')
                    }
                    return data
                  })
                  .then(data => {
                    console.log('Emergency call initiated:', data)
                    alert(`✅ Emergency call placed to ${phone}\n\nCall Status: ${data.status}\nCall SID: ${data.call_sid}`)
                  })
                  .catch(err => {
                    console.error('Emergency call failed:', err)
                    alert(`❌ Failed to place emergency call!\n\nError: ${err.message}\n\n${err.message.includes('credentials') ? 'Setup required: Set TWILIO_ACCOUNT_SID, TWILIO_AUTH_TOKEN, and TWILIO_PHONE_NUMBER environment variables.' : 'Please try calling manually.'}`)
                  })
                } else {
                  alert('No emergency contact configured. Please add a contact first.')
                }
              }}
              startDemo={startDemoStream}
              stopDemo={stopDemoStream}
              demoRunning={demoRunning}
            />
          } />

          <Route path="/contacts" element={<Contacts contacts={contacts} onAdd={addContact} />} />
          <Route path="/history" element={<History history={history} onClear={clearHistory} />} />
          <Route path="/register" element={<Register />} />
        </Routes>
      </main>
    </div>
  )
}

export default App
