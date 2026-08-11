# VitaPendant Database Integration

## Overview
Added SQLite database to store contacts, connection logs, and fall events.

## Database File
- **Location**: `backend/vitapendant.db`
- **Type**: SQLite
- **ORM**: SQLAlchemy

## Database Tables

### 1. contacts
Stores emergency contact information.

**Columns:**
- `id` (Integer, Primary Key)
- `name` (String, Not Null)
- `phone` (String, Not Null)
- `relation` (String, Nullable)
- `is_primary` (Boolean, Default: False)
- `created_at` (DateTime, Default: now)

### 2. connection_logs
Tracks VitaPendant Bluetooth connection history.

**Columns:**
- `id` (Integer, Primary Key)
- `device_name` (String, Nullable)
- `device_id` (String, Nullable)
- `connected_at` (DateTime, Default: now)
- `disconnected_at` (DateTime, Nullable)
- `status` (String, Default: "connected") - Options: connected, disconnected, error

### 3. fall_events
Logs all fall detection events and AI inference results.

**Columns:**
- `id` (Integer, Primary Key)
- `timestamp` (DateTime, Default: now)
- `fall_detected` (Boolean, Default: False)
- `confidence_score` (String, Nullable)
- `sensor_data` (String, Nullable) - JSON string
- `alert_sent` (Boolean, Default: False)

## API Endpoints

### Contacts
- `GET /contacts` - List all contacts
- `POST /contacts?name=...&phone=...&relation=...&is_primary=false` - Add contact
- `DELETE /contacts/{contact_id}` - Delete contact

### Connection Logs
- `POST /connections/log?device_name=...&device_id=...&status=connected` - Log connection
- `GET /connections/history?limit=50` - Get connection history
- `PUT /connections/{log_id}/disconnect` - Log disconnection

### Fall Events
- `GET /fall-events?limit=100` - Get fall event history

## Frontend Integration

The frontend now syncs with the backend database:

1. **Contacts Page**: 
   - Loads contacts from backend on page load
   - Adds/deletes sync to backend database
   - Falls back to localStorage if backend unavailable

2. **Bluetooth Connection**:
   - Logs connection events when "Connect VitaPendant" button clicked
   - Tracks disconnection events
   - Stores device name and ID

3. **History Page**:
   - Can be extended to show fall_events from backend
   - Currently uses localStorage

## Backend Server

**Current Port**: 8001 (changed from 8000 to avoid conflicts)
**URL**: http://127.0.0.1:8001

To update frontend to use port 8001, set:
```javascript
window.BACKEND_URL = 'http://localhost:8001'
```

Or update all backend fetch calls from:
```javascript
const backend = window.BACKEND_URL || 'http://localhost:8000'
```
To:
```javascript
const backend = window.BACKEND_URL || 'http://localhost:8001'
```

## Database Initialization

The database is automatically created on first run by `init_db()` in `app/main.py`.

## Dependencies

Added to `requirements.txt`:
- `sqlalchemy` - ORM and database toolkit
