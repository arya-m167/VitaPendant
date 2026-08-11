import React from 'react'

export default function History({ history, onClear }) {
  return (
    <div>
      <h2>User History</h2>
      <div style={{marginBottom:12}}>
        <button className="pill-btn muted" onClick={onClear}>Clear History</button>
      </div>

      <div className="history-cards">
        {history.length === 0 && <div className="muted">No events recorded.</div>}
        {history.map((h, i) => (
          <div className="history-card" key={i}>
            <div className="hc-row">
              <div className="hc-time">{new Date(h.ts).toLocaleString()}</div>
              <div className={`hc-status ${h.result && h.result.fall ? 'danger' : 'ok'}`}>{h.result && h.result.fall ? 'Fall' : 'OK'}</div>
            </div>
            <div className="small">sample: {JSON.stringify(h.sample)}</div>
          </div>
        ))}
      </div>
    </div>
  )
}
