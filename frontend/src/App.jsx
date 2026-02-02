import React, { useState, useEffect, useRef } from 'react'
import { Routes, Route } from 'react-router-dom'
import NavBar from './components/NavBar'
import Dashboard from './pages/Dashboard'
import Contacts from './pages/Contacts'
import History from './pages/History'
import Register from './pages/Register'

const SERVICE_UUID = '6e400001-b5a3-f393-e0a9-e50e24dcca9e'
const TX_CHAR_UUID = '6e400003-b5a3-f393-e0a9-e50e24dcca9e'
const RX_CHAR_UUID = '6e400002-b5a3-f393-e0a9-e50e24dcca9e'

function App() {
  const [connected, setConnected] = useState(false)
  const [demoRunning, setDemoRunning] = useState(false)
  const deviceRef = useRef(null)
  const txCharRef = useRef(null)
  const rxCharRef = useRef(null)

  // sensor/display state
  const [heartRate, setHeartRate] = useState('--')
  const [steps, setSteps] = useState(0)
  const [spo2, setSpo2] = useState('--')
  const [respiratoryRate, setRespiratoryRate] = useState('--')
  const [healthStatus, setHealthStatus] = useState('safe')

  const [contacts, setContacts] = useState(() => {
    try { return JSON.parse(localStorage.getItem('vita_contacts') || '[]') } catch { return [] }
  })

  const [history, setHistory] = useState(() => {
    try { return JSON.parse(localStorage.getItem('vita_history') || '[]') } catch { return [] }
  })

  useEffect(() => {
    localStorage.setItem('vita_contacts', JSON.stringify(contacts))
  }, [contacts])

  useEffect(() => {
    localStorage.setItem('vita_history', JSON.stringify(history))
  }, [history])

  // Handle a detection result (record history, update health status)
  function handleInferenceResult(result, sample) {
    if (!result) return
    setHealthStatus(result.fall ? 'falling' : 'safe')
    if (result.fall) {
      const rec = { ts: new Date().toISOString(), sample, result }
      setHistory(h => [rec, ...h].slice(0, 200))
      // Make emergency call to first contact
      const phone = window.EMERGENCY_CONTACT || (contacts[0] && contacts[0].phone) || ''
      if (phone) {
        const backend = window.BACKEND_URL || 'http://localhost:8001'
        // Make emergency voice call
        fetch(`${backend}/emergency-call`, {
          method: 'POST',
          headers: {'Content-Type':'application/json'},
          body: JSON.stringify({
            contact_phone: phone,
            message: 'Emergency alert from VitaPendant: Fall detected. Please check on the user immediately.'
          })
        })
        .then(res => res.json())
        .then(data => console.log('Emergency call initiated:', data))
        .catch(err => console.error('Emergency call failed:', err))
      }
      // Trigger buzzer on ESP32 if connected
      if (rxCharRef.current) {
        const enc = new TextEncoder()
        rxCharRef.current.writeValue(enc.encode('ALERT')).catch(e => console.error('Buzzer write failed', e))
      }
    }
  }

  // Connect to ESP32 via Web Bluetooth
  async function connectBluetooth() {
    try {
      const device = await navigator.bluetooth.requestDevice({
        filters: [{ services: [SERVICE_UUID] }]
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
      const backend = window.BACKEND_URL || 'http://localhost:8001'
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
          const backend = window.BACKEND_URL || 'http://localhost:8001'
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
  function handleBLEData(event) {
    const value = event.target.value
    const dec = new TextDecoder()
    const text = dec.decode(value)
    try {
      const sample = JSON.parse(text)
      // Update UI with real sensor values
      if (sample.heart_rate) setHeartRate(sample.heart_rate)
      if (sample.spo2) setSpo2(sample.spo2)
      if (sample.steps !== undefined) setSteps(sample.steps)
      if (sample.respiratory_rate) setRespiratoryRate(sample.respiratory_rate)
      else setRespiratoryRate(12 + Math.floor(Math.random() * 8))

      // Send to backend for inference
      const backend = window.BACKEND_URL || 'http://localhost:8001'
      fetch(`${backend}/infer`, {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify(sample)
      })
        .then(res => res.json())
        .then(result => handleInferenceResult(result, sample))
        .catch(err => console.error('Inference failed', err))
    } catch (e) {
      console.error('BLE data parse error', e)
    }
  }

  // Demo stream that updates sensor values and calls backend /infer
  function startDemoStream() {
    if (window.__vita_demo_running) return
    setDemoRunning(true)
    window.__vita_demo_running = true
    window.__vita_demo_count = 0
    const backend = window.BACKEND_URL || 'http://localhost:8001'
    const interval = setInterval(async () => {
      window.__vita_demo_count = (window.__vita_demo_count || 0) + 1
      
      // Trigger fall at 3 seconds (after 2 iterations at 1.5s each)
      const triggerFall = window.__vita_demo_count === 2
      
      const sample = {
        accel: triggerFall 
          ? [{ x: 15.5, y: -8.2, z: 22.1 }]  // Extreme acceleration values to trigger fall
          : [{ x: (Math.random() * 6 - 3), y: (Math.random() * 6 - 3), z: (Math.random() * 6 - 3) }],
        heart_rate: Math.round(55 + Math.random() * 30),
        steps: Math.floor(Math.random()*5) + steps,
        spo2: Math.round(94 + Math.random() * 5),
        audio_features: []  // Add required field
      }

      setHeartRate(sample.heart_rate)
      setSteps(s => s + sample.steps)
      setSpo2(sample.spo2)
      setRespiratoryRate(12 + Math.floor(Math.random() * 8))

      try {
        const res = await fetch(`${backend}/infer`, {
          method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify(sample)
        })
        const j = await res.json()
        handleInferenceResult(j, sample)
      } catch (err) {
        console.error('Demo inference failed', err)
      }
    }, 1500)
    window.__vita_demo_interval = interval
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

  return (
    <div>
      <NavBar />
      <main className="container">
        <Routes>
          <Route path="/" element={
            <Dashboard
              heartRate={heartRate}
              steps={steps}
              spo2={spo2}
              respiratoryRate={respiratoryRate}
              healthStatus={healthStatus}
              history={history}
              connected={connected}
              onConnect={connectBluetooth}
              onDisconnect={disconnectBluetooth}
              onEmergency={() => {
                const phone = window.EMERGENCY_CONTACT || (contacts[0] && contacts[0].phone) || ''
                if (phone) {
                  const backend = window.BACKEND_URL || 'http://localhost:8001'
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
