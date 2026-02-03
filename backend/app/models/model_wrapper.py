import math
import numpy as np
from typing import List, Dict, Any
import os

from .adapters import sisfall_adapter, microcontroller_adapter, fuzzy_adapter


class SimpleFallDetector:
    """Fallback detector when no external models are available.

    Logic: compute peak accel magnitude; if above threshold -> fall.
    """

    def __init__(self, accel_threshold: float = 2.5):
        self.accel_threshold = accel_threshold

    def predict(self, data: Dict[str, Any]) -> Dict[str, Any]:
        accel = data.get("accel", [])
        if not accel:
            return {"fall": False, "score": 0.0}

        mags = [math.sqrt(s["x"] ** 2 + s["y"] ** 2 + s["z"] ** 2) for s in accel]
        peak = float(np.max(mags))
        score = min(1.0, (peak - self.accel_threshold) / max(1e-6, self.accel_threshold))
        fall = peak >= self.accel_threshold
        return {"fall": bool(fall), "score": float(score), "peak_g": peak}


def predict(data: Dict[str, Any]) -> Dict[str, Any]:
    """Public wrapper used by the API.

    Order of preference:
      1. SisFall adapter
      2. Fuzzy Logic adapter (multi-sensor: accelerometer + sound)
      3. Microcontroller adapter
      4. Fallback heuristic
    """
    # Try SisFall adapter
    try:
        if getattr(sisfall_adapter, 'available', False) and sisfall_adapter.predict:
            out = sisfall_adapter.predict(data)
            if isinstance(out, dict) and 'fall' in out:
                return out
            if isinstance(out, (float, int)):
                return {'fall': bool(out > 0.5), 'score': float(out)}
    except Exception:
        pass

    # Try Fuzzy Logic adapter (multi-sensor analysis)
    try:
        if getattr(fuzzy_adapter, 'available', False) and fuzzy_adapter.predict:
            out = fuzzy_adapter.predict(data)
            if isinstance(out, dict) and 'fall' in out:
                return out
            if isinstance(out, (float, int)):
                return {'fall': bool(out > 0.5), 'score': float(out)}
    except Exception:
        pass

    # Try microcontroller adapter
    try:
        if getattr(microcontroller_adapter, 'available', False) and microcontroller_adapter.predict:
            out = microcontroller_adapter.predict(data)
            if isinstance(out, dict) and 'fall' in out:
                return out
            if isinstance(out, (float, int)):
                return {'fall': bool(out > 0.5), 'score': float(out)}
    except Exception:
        pass

    # fallback
    detector = SimpleFallDetector()
    return detector.predict(data)
