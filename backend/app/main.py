from fastapi import FastAPI, HTTPException, Depends, Response, WebSocket, WebSocketDisconnect
from fastapi.responses import HTMLResponse
from fastapi.middleware.cors import CORSMiddleware
from sqlalchemy.orm import Session
from .schemas import SensorData, InferResult, AlertRequest, EmergencyCallRequest, UserCreate, UserResponse
from .models import model_wrapper
from .alert import send_sms
from .database import init_db, get_db, Contact, ConnectionLog, FallEvent, User, hash_password
from datetime import datetime
import asyncio
import html
import json
import os
import threading
from twilio.rest import Client
from dotenv import load_dotenv
import serial

app = FastAPI(title="VitaPendant Fall Detection API")

# Load environment variables from backend/.env if present
load_dotenv(os.path.join(os.path.dirname(__file__), "..", ".env"))

# Initialize database
init_db()

ws_clients = set()
ws_lock = threading.Lock()
serial_thread_started = False
serial_loop = None


def _broadcast_serial(line: str):
    if serial_loop is None:
        return

    async def _send():
        dead = []
        with ws_lock:
            clients = list(ws_clients)
        for ws in clients:
            try:
                await ws.send_text(line)
            except Exception:
                dead.append(ws)
        if dead:
            with ws_lock:
                for ws in dead:
                    ws_clients.discard(ws)

    asyncio.run_coroutine_threadsafe(_send(), serial_loop)


def _serial_reader(port: str, baud: int):
    try:
        ser = serial.Serial(port, baud, timeout=1)
    except Exception as exc:
        print(f"Serial open failed: {exc}")
        return

    print(f"Serial reader started on {port} @ {baud}")
    while True:
        try:
            line = ser.readline().decode("utf-8", errors="ignore").strip()
            if line:
                _broadcast_serial(line)
        except Exception as exc:
            print(f"Serial read error: {exc}")
            break


@app.on_event("startup")
async def start_serial():
    global serial_thread_started, serial_loop
    if serial_thread_started:
        return

    serial_loop = asyncio.get_running_loop()
    port = os.getenv("SERIAL_PORT", "COM7")
    baud = int(os.getenv("SERIAL_BAUD", "115200"))
    thread = threading.Thread(target=_serial_reader, args=(port, baud), daemon=True)
    thread.start()
    serial_thread_started = True

app.add_middleware(
    CORSMiddleware,
    allow_origins=["*"],
    allow_credentials=True,
    allow_methods=["*"],
    allow_headers=["*"],
)


@app.get("/")
async def root():
    return {"status": "ok", "service": "VitaPendant Fall Detection API"}


@app.get("/favicon.ico")
async def favicon():
    return Response(status_code=204)


@app.websocket("/ws")
async def websocket_stream(ws: WebSocket):
    await ws.accept()
    with ws_lock:
        ws_clients.add(ws)
    try:
        while True:
            await ws.receive_text()
    except WebSocketDisconnect:
        with ws_lock:
            ws_clients.discard(ws)


@app.get("/dashboard", response_class=HTMLResponse)
async def dashboard(db: Session = Depends(get_db)):
        contacts = db.query(Contact).order_by(Contact.created_at.desc()).limit(50).all()
        logs = db.query(ConnectionLog).order_by(ConnectionLog.connected_at.desc()).limit(50).all()
        events = db.query(FallEvent).order_by(FallEvent.timestamp.desc()).limit(50).all()

        def esc(value):
                return html.escape(str(value)) if value is not None else ""

        contact_rows = "".join(
                f"<tr><td>{esc(c.name)}</td><td>{esc(c.phone)}</td><td>{esc(c.relation)}</td>"
                f"<td>{'yes' if c.is_primary else 'no'}</td><td>{esc(c.created_at)}</td></tr>"
                for c in contacts
        )

        log_rows = "".join(
                f"<tr><td>{esc(l.device_name)}</td><td>{esc(l.device_id)}</td><td>{esc(l.status)}</td>"
                f"<td>{esc(l.connected_at)}</td><td>{esc(l.disconnected_at)}</td></tr>"
                for l in logs
        )

        event_rows = "".join(
                f"<tr><td>{'yes' if e.fall_detected else 'no'}</td><td>{esc(e.confidence_score)}</td>"
                f"<td>{'yes' if e.alert_sent else 'no'}</td><td>{esc(e.timestamp)}</td></tr>"
                for e in events
        )

        html_page = f"""
<!doctype html>
<html lang='en'>
    <head>
        <meta charset='utf-8' />
        <meta name='viewport' content='width=device-width, initial-scale=1' />
        <title>VitaPendant Backend Dashboard</title>
        <style>
            body {{ font-family: Arial, sans-serif; margin: 24px; background: #f7f8fb; color: #123; }}
            h1 {{ margin: 0 0 16px; }}
            h2 {{ margin: 22px 0 10px; }}
            .card {{ background: #fff; border-radius: 12px; padding: 16px; box-shadow: 0 8px 20px rgba(0,0,0,0.06); }}
            table {{ width: 100%; border-collapse: collapse; font-size: 14px; }}
            th, td {{ padding: 8px 10px; border-bottom: 1px solid #e9eef4; text-align: left; }}
            th {{ background: #f2f6ff; }}
            .grid {{ display: grid; gap: 16px; }}
        </style>
    </head>
    <body>
        <h1>VitaPendant Backend Dashboard</h1>
        <div class='grid'>
            <div class='card'>
                <h2>Contacts (last 50)</h2>
                <table>
                    <thead><tr><th>Name</th><th>Phone</th><th>Relation</th><th>Primary</th><th>Created</th></tr></thead>
                    <tbody>{contact_rows or '<tr><td colspan="5">No contacts</td></tr>'}</tbody>
                </table>
            </div>
            <div class='card'>
                <h2>Connection Logs (last 50)</h2>
                <table>
                    <thead><tr><th>Device</th><th>Device ID</th><th>Status</th><th>Connected</th><th>Disconnected</th></tr></thead>
                    <tbody>{log_rows or '<tr><td colspan="5">No connections</td></tr>'}</tbody>
                </table>
            </div>
            <div class='card'>
                <h2>Fall Events (last 50)</h2>
                <table>
                    <thead><tr><th>Fall</th><th>Confidence</th><th>Alert Sent</th><th>Timestamp</th></tr></thead>
                    <tbody>{event_rows or '<tr><td colspan="4">No events</td></tr>'}</tbody>
                </table>
            </div>
        </div>
    </body>
</html>
"""

        return HTMLResponse(content=html_page)


@app.get("/health")
async def health():
    return {"status": "ok"}


@app.post("/infer", response_model=InferResult)
async def infer(data: SensorData, db: Session = Depends(get_db)):
    """Run inference using the configured model wrapper."""
    try:
        result = model_wrapper.predict(data.dict())
        # Log fall event to database
        event = FallEvent(
            fall_detected=bool(result.get("fall", False)),
            confidence_score=str(result.get("score", 0.0)),
            sensor_data=json.dumps(data.dict()),
            alert_sent=False
        )
        db.add(event)
        db.commit()
        return {"fall": bool(result.get("fall", False)), "score": float(result.get("score", 0.0))}
    except Exception as e:
        raise HTTPException(status_code=500, detail=str(e))


@app.post("/alert")
async def alert(req: AlertRequest, db: Session = Depends(get_db)):
    res = send_sms(req.contact_phone, req.message)
    return {"result": res}


@app.post("/emergency-call")
async def emergency_call(req: EmergencyCallRequest, db: Session = Depends(get_db)):
    """Make an emergency voice call using Twilio"""
    try:
        # Get Twilio credentials from environment variables
        account_sid = os.getenv('TWILIO_ACCOUNT_SID', '')
        auth_token = os.getenv('TWILIO_AUTH_TOKEN', '')
        twilio_number = os.getenv('TWILIO_PHONE_NUMBER', '')
        
        if not all([account_sid, auth_token, twilio_number]):
            raise HTTPException(
                status_code=500, 
                detail="Twilio credentials not configured. Set TWILIO_ACCOUNT_SID, TWILIO_AUTH_TOKEN, and TWILIO_PHONE_NUMBER environment variables."
            )
        
        client = Client(account_sid, auth_token)
        
        # Create TwiML for voice message
        twiml_message = f"<Response><Say voice='alice'>{req.message}</Say></Response>"
        
        # Make the call
        call = client.calls.create(
            to=req.contact_phone,
            from_=twilio_number,
            twiml=twiml_message
        )
        
        return {
            "success": True,
            "call_sid": call.sid,
            "status": call.status,
            "message": f"Emergency call initiated to {req.contact_phone}"
        }
    except Exception as e:
        raise HTTPException(status_code=500, detail=f"Failed to make emergency call: {str(e)}")


# Contacts endpoints
@app.get("/contacts")
async def get_contacts(db: Session = Depends(get_db)):
    contacts = db.query(Contact).all()
    return [{"id": c.id, "name": c.name, "phone": c.phone, "relation": c.relation, "is_primary": c.is_primary} for c in contacts]


@app.post("/contacts")
async def add_contact(name: str, phone: str, relation: str = "", is_primary: bool = False, db: Session = Depends(get_db)):
    contact = Contact(name=name, phone=phone, relation=relation, is_primary=is_primary)
    db.add(contact)
    db.commit()
    db.refresh(contact)
    return {"id": contact.id, "name": contact.name, "phone": contact.phone, "relation": contact.relation, "is_primary": contact.is_primary}


@app.delete("/contacts/{contact_id}")
async def delete_contact(contact_id: int, db: Session = Depends(get_db)):
    contact = db.query(Contact).filter(Contact.id == contact_id).first()
    if not contact:
        raise HTTPException(status_code=404, detail="Contact not found")
    db.delete(contact)
    db.commit()
    return {"status": "deleted", "id": contact_id}


# Connection logging endpoints
@app.post("/connections/log")
async def log_connection(device_name: str = "VitaPendant", device_id: str = "", status: str = "connected", db: Session = Depends(get_db)):
    log = ConnectionLog(device_name=device_name, device_id=device_id, status=status)
    db.add(log)
    db.commit()
    db.refresh(log)
    return {"id": log.id, "device_name": log.device_name, "status": log.status, "connected_at": log.connected_at.isoformat()}


@app.get("/connections/history")
async def get_connection_history(limit: int = 50, db: Session = Depends(get_db)):
    logs = db.query(ConnectionLog).order_by(ConnectionLog.connected_at.desc()).limit(limit).all()
    return [{"id": l.id, "device_name": l.device_name, "device_id": l.device_id, "connected_at": l.connected_at.isoformat(), "status": l.status} for l in logs]


@app.put("/connections/{log_id}/disconnect")
async def log_disconnection(log_id: int, db: Session = Depends(get_db)):
    log = db.query(ConnectionLog).filter(ConnectionLog.id == log_id).first()
    if not log:
        raise HTTPException(status_code=404, detail="Connection log not found")
    log.disconnected_at = datetime.utcnow()
    log.status = "disconnected"
    db.commit()
    return {"id": log.id, "status": log.status}


# Fall events endpoint
@app.get("/fall-events")
async def get_fall_events(limit: int = 100, db: Session = Depends(get_db)):
    events = db.query(FallEvent).order_by(FallEvent.timestamp.desc()).limit(limit).all()
    return [{"id": e.id, "timestamp": e.timestamp.isoformat(), "fall_detected": e.fall_detected, "confidence_score": e.confidence_score, "alert_sent": e.alert_sent} for e in events]

# User registration endpoint
@app.post("/auth/register", response_model=UserResponse)
async def register_user(user: UserCreate, db: Session = Depends(get_db)):
    # Check if username already exists
    existing_user = db.query(User).filter(User.username == user.username).first()
    if existing_user:
        raise HTTPException(status_code=400, detail="Username already taken")
    
    # Check if email already exists
    existing_email = db.query(User).filter(User.email == user.email).first()
    if existing_email:
        raise HTTPException(status_code=400, detail="Email already registered")
    
    # Create new user
    hashed_password = hash_password(user.password)
    new_user = User(
        username=user.username,
        email=user.email,
        password_hash=hashed_password,
        full_name=user.full_name
    )
    db.add(new_user)
    db.commit()
    db.refresh(new_user)
    
    return {
        "id": new_user.id,
        "username": new_user.username,
        "email": new_user.email,
        "full_name": new_user.full_name,
        "created_at": new_user.created_at.isoformat(),
        "is_active": new_user.is_active
    }


@app.get("/auth/users")
async def list_users(db: Session = Depends(get_db)):
    """List all registered users (for admin/testing purposes)"""
    users = db.query(User).all()
    return [{
        "id": u.id,
        "username": u.username,
        "email": u.email,
        "full_name": u.full_name,
        "created_at": u.created_at.isoformat(),
        "is_active": u.is_active
    } for u in users]