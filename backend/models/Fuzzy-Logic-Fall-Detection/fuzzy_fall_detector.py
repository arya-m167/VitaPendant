"""
Fuzzy Logic Based Fall Detection and Danger Estimation
Inspired by: https://github.com/YashBachwana/Fuzzy-Logic-Based-Fall-Detection-and-Danger-Estimation

This module implements fuzzy logic to assess fall danger levels based on:
- Accelerometer magnitude (Low, Medium, High)
- Sound level in decibels (Low, Medium, High)
Output: Danger level (Low, Medium, High) with confidence score
"""

import numpy as np
from typing import Dict, Any, Tuple


class FuzzyFallDetector:
    """
    Fuzzy logic system for fall detection using accelerometer and sound data.
    
    Fuzzy Sets:
    - Accelerometer: Low (<1.5g), Medium (1.2-3.0g), High (>2.5g)
    - Sound: Low (<50dB), Medium (40-80dB), High (>70dB)
    - Danger: Low, Medium, High
    """
    
    def __init__(self):
        # Accelerometer thresholds (in g-force)
        self.accel_low_max = 1.5
        self.accel_med_min = 1.2
        self.accel_med_max = 3.0
        self.accel_high_min = 2.5
        
        # Sound level thresholds (in dB)
        self.sound_low_max = 50
        self.sound_med_min = 40
        self.sound_med_max = 80
        self.sound_high_min = 70
    
    def triangular_membership(self, x: float, a: float, b: float, c: float) -> float:
        """Triangular membership function."""
        if x <= a or x >= c:
            return 0.0
        elif a < x <= b:
            return (x - a) / (b - a) if b != a else 1.0
        else:  # b < x < c
            return (c - x) / (c - b) if c != b else 1.0
    
    def trapezoidal_membership(self, x: float, a: float, b: float, c: float, d: float) -> float:
        """Trapezoidal membership function."""
        if x <= a or x >= d:
            return 0.0
        elif a < x <= b:
            return (x - a) / (b - a) if b != a else 1.0
        elif b < x <= c:
            return 1.0
        else:  # c < x < d
            return (d - x) / (d - c) if d != c else 1.0
    
    def fuzzify_accel(self, accel_mag: float) -> Dict[str, float]:
        """Convert accelerometer magnitude to fuzzy membership values."""
        low = max(0, min(1, (self.accel_low_max - accel_mag) / self.accel_low_max))
        
        medium = self.triangular_membership(
            accel_mag,
            self.accel_med_min,
            (self.accel_med_min + self.accel_med_max) / 2,
            self.accel_med_max
        )
        
        high = max(0, min(1, (accel_mag - self.accel_high_min) / self.accel_high_min))
        
        return {'low': low, 'medium': medium, 'high': high}
    
    def fuzzify_sound(self, sound_db: float) -> Dict[str, float]:
        """Convert sound level (dB) to fuzzy membership values."""
        low = max(0, min(1, (self.sound_low_max - sound_db) / self.sound_low_max))
        
        medium = self.triangular_membership(
            sound_db,
            self.sound_med_min,
            (self.sound_med_min + self.sound_med_max) / 2,
            self.sound_med_max
        )
        
        high = max(0, min(1, (sound_db - self.sound_high_min) / self.sound_high_min))
        
        return {'low': low, 'medium': medium, 'high': high}
    
    def apply_rules(self, accel_fuzzy: Dict[str, float], sound_fuzzy: Dict[str, float]) -> Dict[str, float]:
        """
        Apply fuzzy inference rules.
        
        Rules:
        1. IF accel=Low AND sound=Low THEN danger=Low
        2. IF accel=Low AND sound=Medium THEN danger=Low
        3. IF accel=Low AND sound=High THEN danger=Medium
        4. IF accel=Medium AND sound=Low THEN danger=Medium
        5. IF accel=Medium AND sound=Medium THEN danger=Medium
        6. IF accel=Medium AND sound=High THEN danger=High
        7. IF accel=High AND sound=Low THEN danger=High
        8. IF accel=High AND sound=Medium THEN danger=High
        9. IF accel=High AND sound=High THEN danger=High
        """
        danger_low = max(
            min(accel_fuzzy['low'], sound_fuzzy['low']),
            min(accel_fuzzy['low'], sound_fuzzy['medium'])
        )
        
        danger_medium = max(
            min(accel_fuzzy['low'], sound_fuzzy['high']),
            min(accel_fuzzy['medium'], sound_fuzzy['low']),
            min(accel_fuzzy['medium'], sound_fuzzy['medium'])
        )
        
        danger_high = max(
            min(accel_fuzzy['medium'], sound_fuzzy['high']),
            min(accel_fuzzy['high'], sound_fuzzy['low']),
            min(accel_fuzzy['high'], sound_fuzzy['medium']),
            min(accel_fuzzy['high'], sound_fuzzy['high'])
        )
        
        return {'low': danger_low, 'medium': danger_medium, 'high': danger_high}
    
    def defuzzify(self, danger_fuzzy: Dict[str, float]) -> Tuple[float, str]:
        """
        Convert fuzzy danger levels to crisp value using centroid method.
        Returns (danger_score, danger_level)
        danger_score: 0.0-1.0 where 0=safe, 1=maximum danger
        """
        # Centroid values for danger levels
        centroids = {'low': 0.2, 'medium': 0.5, 'high': 0.9}
        
        numerator = sum(danger_fuzzy[level] * centroids[level] for level in ['low', 'medium', 'high'])
        denominator = sum(danger_fuzzy.values())
        
        if denominator == 0:
            return 0.0, 'low'
        
        danger_score = numerator / denominator
        
        # Determine danger level
        if danger_score < 0.35:
            danger_level = 'low'
        elif danger_score < 0.7:
            danger_level = 'medium'
        else:
            danger_level = 'high'
        
        return danger_score, danger_level
    
    def predict(self, accel_magnitude: float, sound_level: float = 0.0) -> Dict[str, Any]:
        """
        Main prediction method.
        
        Args:
            accel_magnitude: Peak acceleration magnitude in g-force
            sound_level: Sound level in decibels (optional, defaults to 0)
        
        Returns:
            Dictionary with fall detection result and danger assessment
        """
        # Fuzzify inputs
        accel_fuzzy = self.fuzzify_accel(accel_magnitude)
        sound_fuzzy = self.fuzzify_sound(sound_level)
        
        # Apply inference rules
        danger_fuzzy = self.apply_rules(accel_fuzzy, sound_fuzzy)
        
        # Defuzzify output
        danger_score, danger_level = self.defuzzify(danger_fuzzy)
        
        # Determine if fall detected (threshold at medium danger or higher)
        fall_detected = danger_score >= 0.35
        
        return {
            'fall': fall_detected,
            'score': float(danger_score),
            'danger_level': danger_level,
            'accel_magnitude': float(accel_magnitude),
            'sound_level': float(sound_level),
            'fuzzy_details': {
                'accel_membership': accel_fuzzy,
                'sound_membership': sound_fuzzy,
                'danger_membership': danger_fuzzy
            }
        }


def predict(data: Dict[str, Any]) -> Dict[str, Any]:
    """
    Adapter function for the fuzzy fall detector.
    
    Expected data format:
    {
        'accel': [{'x': float, 'y': float, 'z': float}, ...],
        'sound': float (optional, in dB)
    }
    """
    detector = FuzzyFallDetector()
    
    # Extract accelerometer data
    accel = data.get('accel', [])
    if not accel:
        return {'fall': False, 'score': 0.0, 'danger_level': 'low'}
    
    # Calculate peak acceleration magnitude
    magnitudes = [
        np.sqrt(s.get('x', 0)**2 + s.get('y', 0)**2 + s.get('z', 0)**2)
        for s in accel
    ]
    peak_accel = float(np.max(magnitudes)) if magnitudes else 0.0
    
    # Extract sound level (defaults to 0 if not provided)
    sound_level = float(data.get('sound', 0.0))
    
    # Run fuzzy logic prediction
    return detector.predict(peak_accel, sound_level)
