from fastapi import FastAPI, HTTPException, Depends
from fastapi.middleware.cors import CORSMiddleware
from sqlalchemy.orm import Session
from .schemas import SensorData, InferResult, AlertRequest, EmergencyCallRequest, UserCreate, UserResponse
from .models import model_wrapper
from .alert import send_sms
from .database import init_db, get_db, Contact, ConnectionLog, FallEvent, User, hash_password
from datetime import datetime
import json
import os
from twilio.rest import Client

app = FastAPI(title="VitaPendant Fall Detection API")

# Initialize database
init_db()

app.add_middleware(
    CORSMiddleware,
    allow_origins=["*"],
    allow_credentials=True,
    allow_methods=["*"],
    allow_headers=["*"],
)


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