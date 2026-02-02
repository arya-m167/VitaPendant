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

export default function Dashboard({ heartRate, steps, spo2, respiratoryRate, healthStatus, history = [], connected, onConnect, onDisconnect, onEmergency, startDemo, stopDemo, demoRunning }) {
  // build last 5 samples for display from history (most recent first)
  const last5 = history.slice(0,5)
  const fill = arr => {
    const vals = arr.map(s => s == null ? null : s)
    while (vals.length < 5) vals.push(null)
    return vals
  }

  const spo2Vals = fill(last5.map(h => (h && h.sample && h.sample.spo2) || null))
  const hrVals = fill(last5.map(h => (h && h.sample && h.sample.heart_rate) || null))
  const respVals = fill(last5.map(h => (h && h.sample && h.sample.resp_rate) || null))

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
        <h2>VitaPendant Dashboard</h2>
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
        <div className="result-card sp02">
          <div className="result-main">
            <div className="big">{spo2 || 'N/A'}</div>
            <div className="label">SpO2</div>
          </div>
          <SmallHistoryRow title="SpO2" unit="%" values={spo2Vals} />
        </div>

        <div className="result-card hr">
          <div className="result-main">
            <div className="big">{heartRate || 'N/A'}</div>
            <div className="label">Heart Rate (bpm)</div>
          </div>
          <SmallHistoryRow title="Heart Rate" unit="bpm" values={hrVals} />
        </div>

        <div className="result-card resp">
          <div className="result-main">
            <div className="big">{steps || 'N/A'}</div>
            <div className="label">Steps</div>
          </div>
          <SmallHistoryRow title="Respiratory Rate" unit="/min" values={respVals} />
        </div>

        <div className="result-card">
          <div className="result-main">
            <div className="big">{respiratoryRate || 'N/A'}</div>
            <div className="label">Respiratory Rate (/min)</div>
          </div>
        </div>
      </div>

      <div className="status-row">
        <div className="status-left">
          <div className={`health-pill ${healthStatus === 'falling' ? 'danger' : 'safe'}`}>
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
