import os
from typing import Optional
from dotenv import load_dotenv

load_dotenv()

TWILIO_ACCOUNT_SID = os.getenv("TWILIO_ACCOUNT_SID")
TWILIO_AUTH_TOKEN = os.getenv("TWILIO_AUTH_TOKEN")
TWILIO_FROM_PHONE = os.getenv("TWILIO_FROM_PHONE")


def send_sms(to_phone: str, body: str) -> dict:
    """Send SMS via Twilio if configured. Returns a dict with result info.

    If Twilio creds are missing, returns a benign message for local dev.
    """
    if not (TWILIO_ACCOUNT_SID and TWILIO_AUTH_TOKEN and TWILIO_FROM_PHONE):
        return {"status": "skipped", "reason": "Twilio not configured"}

    from twilio.rest import Client
    client = Client(TWILIO_ACCOUNT_SID, TWILIO_AUTH_TOKEN)
    msg = client.messages.create(body=body, from_=TWILIO_FROM_PHONE, to=to_phone)
    return {"status": "sent", "sid": msg.sid}
