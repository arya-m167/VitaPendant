import math
import numpy as np
from typing import List, Dict, Any
import os

from .adapters import sisfall_adapter, microcontroller_adapter, fuzzy_adapter


class SimpleFallDetector:
    """Fallback detector when no external models are available.

    Logic: compute peak accel magnitude; if above threshold -> fall.
    """

    def __init__(self, accel_threshold: float = 1.5):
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
    
    Aggregates predictions from ALL available AI models:
      1. SisFall Neural Network (deep learning model)
      2. Fuzzy Logic (multi-sensor: accelerometer + sound)
      3. Microcontroller algorithm (threshold-based)
      4. SimpleFallDetector (fallback heuristic)
    
    Uses weighted voting system where all models contribute to final decision.
    Fall is detected if weighted average confidence > threshold.
    """
    predictions = []
    model_names = []
    
    # 1. Try SisFall adapter (Neural Network - High priority)
    try:
        if getattr(sisfall_adapter, 'available', False) and sisfall_adapter.predict:
            out = sisfall_adapter.predict(data)
            if isinstance(out, dict) and 'fall' in out:
                predictions.append({
                    'name': 'SisFall_NN',
                    'fall': bool(out['fall']),
                    'score': float(out.get('score', 0.0)),
                    'weight': 0.40  # 40% weight - neural network is highly accurate
                })
                model_names.append('SisFall_NN')
            elif isinstance(out, (float, int)):
                score = float(out)
                predictions.append({
                    'name': 'SisFall_NN',
                    'fall': bool(score > 0.5),
                    'score': score,
                    'weight': 0.40
                })
                model_names.append('SisFall_NN')
    except Exception as e:
        print(f"SisFall adapter error: {e}")

    # 2. Try Fuzzy Logic adapter (Multi-sensor analysis - High priority)
    try:
        if getattr(fuzzy_adapter, 'available', False) and fuzzy_adapter.predict:
            out = fuzzy_adapter.predict(data)
            if isinstance(out, dict) and 'fall' in out:
                predictions.append({
                    'name': 'Fuzzy_Logic',
                    'fall': bool(out['fall']),
                    'score': float(out.get('score', 0.0)),
                    'weight': 0.30  # 30% weight - considers multiple sensors
                })
                model_names.append('Fuzzy_Logic')
            elif isinstance(out, (float, int)):
                score = float(out)
                predictions.append({
                    'name': 'Fuzzy_Logic',
                    'fall': bool(score > 0.5),
                    'score': score,
                    'weight': 0.30
                })
                model_names.append('Fuzzy_Logic')
    except Exception as e:
        print(f"Fuzzy Logic adapter error: {e}")

    # 3. Try microcontroller adapter (Threshold-based - Medium priority)
    try:
        if getattr(microcontroller_adapter, 'available', False) and microcontroller_adapter.predict:
            out = microcontroller_adapter.predict(data)
            if isinstance(out, dict) and 'fall' in out:
                predictions.append({
                    'name': 'Microcontroller',
                    'fall': bool(out['fall']),
                    'score': float(out.get('score', 0.0)),
                    'weight': 0.20  # 20% weight - simpler algorithm
                })
                model_names.append('Microcontroller')
            elif isinstance(out, (float, int)):
                score = float(out)
                predictions.append({
                    'name': 'Microcontroller',
                    'fall': bool(score > 0.5),
                    'score': score,
                    'weight': 0.20
                })
                model_names.append('Microcontroller')
    except Exception as e:
        print(f"Microcontroller adapter error: {e}")

    # 4. Always include fallback heuristic (Lower priority)
    try:
        detector = SimpleFallDetector()
        out = detector.predict(data)
        predictions.append({
            'name': 'Simple_Heuristic',
            'fall': bool(out['fall']),
            'score': float(out.get('score', 0.0)),
            'weight': 0.15  # 15% weight - basic threshold check
        })
        model_names.append('Simple_Heuristic')
    except Exception as e:
        print(f"Simple detector error: {e}")

    # Aggregate predictions using weighted voting
    if not predictions:
        # No models available - return safe default
        return {"fall": False, "score": 0.0, "models_used": [], "error": "No models available"}
    
    # Normalize weights to sum to 1.0
    total_weight = sum(p['weight'] for p in predictions)
    for p in predictions:
        p['normalized_weight'] = p['weight'] / total_weight
    
    # Calculate weighted average score
    weighted_score = sum(p['score'] * p['normalized_weight'] for p in predictions)
    
    # Calculate weighted vote for fall detection
    fall_weight = sum(p['normalized_weight'] for p in predictions if p['fall'])
    
    # Decision threshold: Fall detected if weighted vote > 0.25 OR weighted score > 0.35 (VERY SENSITIVE)
    final_fall = fall_weight > 0.25 or weighted_score > 0.35
    
    # Prepare detailed response
    result = {
        "fall": bool(final_fall),
        "score": float(weighted_score),
        "confidence": float(fall_weight if final_fall else (1.0 - fall_weight)),
        "models_used": model_names,
        "model_details": [
            {
                "name": p['name'],
                "prediction": p['fall'],
                "score": p['score'],
                "weight": p['normalized_weight']
            }
            for p in predictions
        ]
    }
    
    # Log aggregation for debugging
    print(f"\n🤖 AI Model Aggregation:")
    print(f"   Models used: {', '.join(model_names)}")
    print(f"   Weighted score: {weighted_score:.3f}")
    print(f"   Fall weight: {fall_weight:.3f}")
    print(f"   Final decision: {'⚠️ FALL DETECTED' if final_fall else '✅ Safe'}")
    for p in predictions:
        print(f"   - {p['name']}: {'FALL' if p['fall'] else 'Safe'} (score: {p['score']:.3f}, weight: {p['normalized_weight']:.2%})")
    
    return result
