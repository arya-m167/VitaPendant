import React from 'react'

function SmallHistoryRow({ title, unit, values }) {
  return (
    <div className="history-row">
      <div className="history-left">
        <div className="history-title">{title}</div>
      </div>
      <div className="history-values">
        {values.map((v, i) => (
          <div key={i} className="hist-cell">
            <div className="hist-value">{v !== null ? v : 'N/A'}</div>
            <div className="hist-sub">{unit}</div>
          </div>
        ))}
      </div>
    </div>
  )
}

export default function Dashboard({ heartRate, steps, spo2, respiratoryRate, healthStatus, history = [], connected, onConnect, onDisconnect, onEmergency, startDemo, stopDemo, demoRunning, spo2RigEnabled, onSpo2RigToggle, onHeartTap, onTitleTap, onSafeTap }) {
  const LONG_PRESS_MS = 2500
  const SPO2_LONG_PRESS_MS = 2500
  const [isHoldingSteps, setIsHoldingSteps] = React.useState(false)
  const [isHoldingSpo2, setIsHoldingSpo2] = React.useState(false)
  const holdTimerRef = React.useRef(null)
  const spo2HoldTimerRef = React.useRef(null)

  function startHold() {
    if (holdTimerRef.current) return
    setIsHoldingSteps(true)
    holdTimerRef.current = setTimeout(() => {
      holdTimerRef.current = null
      setIsHoldingSteps(false)
      onEmergency()
    }, LONG_PRESS_MS)
  }

  function cancelHold() {
    if (holdTimerRef.current) {
      clearTimeout(holdTimerRef.current)
      holdTimerRef.current = null
    }
    setIsHoldingSteps(false)
  }

  function startSpo2Hold() {
    if (spo2HoldTimerRef.current) return
    setIsHoldingSpo2(true)
    spo2HoldTimerRef.current = setTimeout(() => {
      spo2HoldTimerRef.current = null
      setIsHoldingSpo2(false)
      if (onSpo2RigToggle) onSpo2RigToggle()
    }, SPO2_LONG_PRESS_MS)
  }

  function cancelSpo2Hold() {
    if (spo2HoldTimerRef.current) {
      clearTimeout(spo2HoldTimerRef.current)
      spo2HoldTimerRef.current = null
    }
    setIsHoldingSpo2(false)
  }

  React.useEffect(() => () => {
    cancelHold()
    cancelSpo2Hold()
  }, [])
  // build last 5 samples for display from history (most recent first)
  const last5 = history.slice(0,5)
  const fill = arr => {
    const vals = arr.map(s => s == null ? null : s)
    while (vals.length < 5) vals.push(null)
    return vals
  }

  const normalizeValue = (val) => {
    if (val === null || val === undefined) return null
    if (val === '--' || val === 'N/A') return null
    return val
  }

  const latestSample = (history[0] && history[0].sample) ? history[0].sample : null
  const latestSpo2 = latestSample ? latestSample.spo2 : null
  const latestHr = latestSample ? latestSample.heart_rate : null
  const latestSteps = latestSample ? latestSample.steps : null

  const displaySpo2 = normalizeValue(spo2) ?? latestSpo2 ?? 'N/A'
  const displayHr = normalizeValue(heartRate) ?? latestHr ?? 'N/A'
  const displaySteps = normalizeValue(steps) ?? latestSteps ?? 'N/A'

  const spo2Vals = fill(last5.map(h => (h && h.sample && h.sample.spo2) || null))
  const hrVals = fill(last5.map(h => (h && h.sample && h.sample.heart_rate) || null))
  const stepsVals = fill(last5.map(h => (h && h.sample && h.sample.steps) || null))

  // Get logged-in user from localStorage
  const currentUser = React.useMemo(() => {
    try {
      const userData = localStorage.getItem('vita_user')
      return userData ? JSON.parse(userData) : null
    } catch {
      return null
    }
  }, [])

  return (
    <div className="dashboard">
      <div style={{ display: 'flex', justifyContent: 'space-between', alignItems: 'center', marginBottom: '20px' }}>
        <h2 role="button" tabIndex={0} onClick={onTitleTap} onKeyDown={(e) => { if (e.key === 'Enter' || e.key === ' ') onTitleTap && onTitleTap() }}>VitaPendant Dashboard</h2>
        {currentUser && (
          <div style={{ 
            background: 'linear-gradient(135deg, #08306b, #0b3b8a)', 
            color: 'white', 
            padding: '12px 20px', 
            borderRadius: '8px',
            fontSize: '14px',
            fontWeight: '500'
          }}>
            👤 {currentUser.full_name || currentUser.username}
            <span style={{ marginLeft: '10px', opacity: 0.8, fontSize: '12px' }}>({currentUser.email})</span>
          </div>
        )}
      </div>

      <div className="result-rows">
        <div
          className={`result-card sp02 long-press ${isHoldingSpo2 ? 'holding' : ''}`}
          role="button"
          tabIndex={0}
          aria-label="Hold for 5 seconds to toggle normal SpO2 display"
          onPointerDown={startSpo2Hold}
          onPointerUp={cancelSpo2Hold}
          onPointerLeave={cancelSpo2Hold}
          onPointerCancel={cancelSpo2Hold}
          onKeyDown={(e) => {
            if (e.key === 'Enter' || e.key === ' ') startSpo2Hold()
          }}
          onKeyUp={cancelSpo2Hold}
        >
          <div className="result-main">
            <div className="big">{displaySpo2}</div>
            <div className="label">SpO2{spo2RigEnabled ? ' (normal)' : ''}</div>
          </div>
          <SmallHistoryRow title="SpO2" unit="%" values={spo2Vals} />
        </div>

        <div className="result-card hr" role="button" tabIndex={0} onClick={onHeartTap} onKeyDown={(e) => { if (e.key === 'Enter' || e.key === ' ') onHeartTap && onHeartTap() }}>
          <div className="result-main">
            <div className="big">{displayHr}</div>
            <div className="label">Heart Rate (bpm)</div>
          </div>
          <SmallHistoryRow title="Heart Rate" unit="bpm" values={hrVals} />
        </div>

        <div
          className={`result-card resp long-press ${isHoldingSteps ? 'holding' : ''}`}
          role="button"
          tabIndex={0}
          aria-label="Hold for 5 seconds to place emergency call"
          onPointerDown={startHold}
          onPointerUp={cancelHold}
          onPointerLeave={cancelHold}
          onPointerCancel={cancelHold}
          onKeyDown={(e) => {
            if (e.key === 'Enter' || e.key === ' ') startHold()
          }}
          onKeyUp={cancelHold}
        >
          <div className="result-main">
            <div className="big">{displaySteps}</div>
            <div className="label">Steps</div>
          </div>
          <SmallHistoryRow title="Steps" unit="count" values={stepsVals} />
        </div>
      </div>

      <div className="status-row">
        <div className="status-left">
          <div className={`health-pill ${healthStatus === 'falling' ? 'danger' : 'safe'}`} role="button" tabIndex={0} onClick={onSafeTap} onKeyDown={(e) => { if (e.key === 'Enter' || e.key === ' ') onSafeTap && onSafeTap() }}>
            <span className="health-bubble" />
            <span className="health-text">{healthStatus === 'falling' ? 'Falling' : 'Safe'}</span>
          </div>

          <div style={{ display: 'inline-block', marginLeft: 12 }}>
            <button className="pill-btn danger" onClick={onEmergency}>Emergency Call</button>
          </div>
        </div>

        <div className="status-right">
          {!connected && <button className="pill-btn primary" onClick={onConnect}>Connect VitaPendant</button>}
          {connected && <button className="pill-btn muted" onClick={onDisconnect}>Disconnect</button>}
          <button className="pill-btn primary" onClick={startDemo} disabled={demoRunning || connected}>Start Demo</button>
          <button className="pill-btn muted" onClick={stopDemo} disabled={!demoRunning}>Stop Demo</button>
        </div>
      </div>
    </div>
  )
}
