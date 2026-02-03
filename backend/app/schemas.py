from pydantic import BaseModel, EmailStr
from typing import List, Optional


class AccelSample(BaseModel):
    x: float
    y: float
    z: float


class SensorData(BaseModel):
    accel: List[AccelSample]
    heart_rate: Optional[float]
    spo2: Optional[int] = None
    steps: Optional[int] = None
    audio_features: Optional[List[float]]
    sound: Optional[float] = None  # Sound level in decibels for fuzzy logic model


class InferResult(BaseModel):
    fall: bool
    score: float


class AlertRequest(BaseModel):
    contact_phone: str
    message: str


class EmergencyCallRequest(BaseModel):
    contact_phone: str
    message: Optional[str] = "Emergency alert from VitaPendant: Fall detected. Please check on the user immediately."


class UserCreate(BaseModel):
    username: str
    email: EmailStr
    password: str
    full_name: Optional[str] = None


class UserResponse(BaseModel):
    id: int
    username: str
    email: str
    full_name: Optional[str]
    created_at: str
    is_active: bool