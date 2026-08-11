# VitaPendant Backend

Minimal FastAPI backend that exposes:
- `POST /infer` — accepts sensor JSON, returns fall prediction
- `POST /alert` — sends SMS via Twilio (if configured)

Quickstart

1. Create a virtualenv and install:

```bash
python -m venv .venv
.venv\Scripts\activate
pip install -r requirements.txt
```

2. Copy `.env.example` to `.env` and fill Twilio creds.

3. Run:

```bash
uvicorn app.main:app --reload --port 8000
```

Replace the placeholder model in `app/models/model_wrapper.py` with the real model code or import from cloned repos.

Cloning the two AI model repos

There are helper scripts to clone the two GitHub repositories used by this project. Run one of the scripts from the `backend/scripts` folder:

Windows (PowerShell / cmd):

```powershell
backend\scripts\clone_models.bat
```

Unix / Git Bash:

```bash
./backend/scripts/clone_models.sh
```

After cloning, you may need to adapt import paths inside `backend/app/models/model_wrapper.py` so that the model modules can be imported (it tries several common names by default).

If you prefer to vendor only the model files you need, copy them into `backend/models/` and ensure a Python package import path (an `__init__.py` file) exists.
