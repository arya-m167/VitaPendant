"""Small runner to exercise the adapter + model wrapper locally.

Usage: python backend/scripts/run_adapter_demo.py
"""
import json
from app.models import model_wrapper

sample = {
    "accel": [{"x": 0.1, "y": 0.2, "z": 2.9}],
    "heart_rate": 72.0,
    "audio_features": [0.5]
}

def main():
    out = model_wrapper.predict(sample)
    print("Predict output:", json.dumps(out))

if __name__ == '__main__':
    main()
