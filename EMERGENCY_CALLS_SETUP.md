# VitaPendant Emergency Call Setup with Twilio

## Features Added
- **Automatic Emergency Calls**: When a fall is detected, the system automatically calls the first contact in your contacts list
- **Manual Emergency Calls**: Clicking the "Emergency Call" button will immediately call your emergency contact
- **Voice Messages**: Calls include a voice message explaining the emergency situation

## Setup Instructions

### 1. Get Twilio Account
1. Go to [https://www.twilio.com/](https://www.twilio.com/)
2. Sign up for a free account (includes trial credits)
3. Verify your account

### 2. Get Your Twilio Credentials
1. Go to [Twilio Console](https://console.twilio.com/)
2. Copy your **Account SID** and **Auth Token**
3. Get a Twilio phone number:
   - Go to Phone Numbers → Manage → Buy a number
   - Choose a number with Voice capabilities
   - Complete the purchase (free with trial credits)

### 3. Configure Environment Variables
Create a `.env` file in the `backend` folder with:

```
TWILIO_ACCOUNT_SID=ACxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx
TWILIO_AUTH_TOKEN=your_auth_token_here
TWILIO_PHONE_NUMBER=+1234567890
```

**On Windows PowerShell**, you can also set them temporarily:
```powershell
$env:TWILIO_ACCOUNT_SID="ACxxxxxxxx"
$env:TWILIO_AUTH_TOKEN="your_token"
$env:TWILIO_PHONE_NUMBER="+1234567890"
```

### 4. Verify Phone Numbers (Trial Account)
If using a trial account, you must verify the phone numbers you want to call:
1. Go to Phone Numbers → Manage → Verified Caller IDs
2. Click "Add a new number"
3. Enter the emergency contact number
4. Complete the verification process

### 5. Start the Backend
```bash
cd backend
python -m uvicorn app.main:app --host 127.0.0.1 --port 8001 --reload-dir app
```

## How It Works

### Automatic Fall Detection
1. System detects a fall through accelerometer data
2. Automatically retrieves the first contact from your contacts list
3. Makes a voice call with the message: *"Emergency alert from VitaPendant: Fall detected. Please check on the user immediately."*

### Manual Emergency Button
1. User clicks "Emergency Call" button on dashboard
2. System retrieves the first contact from your contacts list
3. Makes a voice call with the message: *"Emergency alert from VitaPendant: User has manually triggered an emergency call. Please check on them immediately."*
4. Shows confirmation alert in the browser

## API Endpoint

### POST `/emergency-call`
Makes an emergency voice call using Twilio.

**Request Body:**
```json
{
  "contact_phone": "+1234567890",
  "message": "Emergency alert from VitaPendant: Fall detected."
}
```

**Response:**
```json
{
  "success": true,
  "call_sid": "CAxxxxxxxx",
  "status": "queued",
  "message": "Emergency call initiated to +1234567890"
}
```

## Testing
1. Add a contact in the Contacts page with a verified phone number
2. Click "Start Demo" to simulate sensor data
3. The system will occasionally trigger fall detection
4. You should receive an actual phone call!

Or click the "Emergency Call" button to test manual triggering.

## Troubleshooting

### "Twilio credentials not configured" Error
- Make sure all three environment variables are set
- Restart the backend server after setting them

### Call Not Going Through
- Verify the phone number format includes country code (e.g., +1 for US)
- For trial accounts, ensure the number is verified in Twilio console
- Check your Twilio account balance/credits

### No Contacts Configured
- Go to the Contacts page and add at least one contact
- The system uses the first contact in your list for emergency calls

## Cost
- **Trial Account**: Free with $15 credit, enough for testing
- **Production**: ~$0.013/min for outbound calls (varies by country)
- Recommended: Set up billing alerts in Twilio console
