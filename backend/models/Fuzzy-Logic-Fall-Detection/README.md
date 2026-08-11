# Fuzzy Logic Based Fall Detection and Danger Estimation

This module implements a fuzzy logic-based fall detection system inspired by [YashBachwana's Fuzzy Logic Fall Detection](https://github.com/YashBachwana/Fuzzy-Logic-Based-Fall-Detection-and-Danger-Estimation).

## Features

- **Multi-sensor Analysis**: Combines accelerometer and sound level data
- **Fuzzy Logic Inference**: Uses fuzzy sets to assess danger levels
- **Three Danger Levels**: Low, Medium, High based on sensor inputs
- **Robust Decision Making**: Handles uncertainty in sensor readings

## Inputs

1. **Accelerometer Data**: 3-axis acceleration (x, y, z) in g-force
2. **Sound Level**: Ambient sound in decibels (optional)

## Output

- `fall`: Boolean indicating if a fall is detected
- `score`: Danger score from 0.0 (safe) to 1.0 (high danger)
- `danger_level`: 'low', 'medium', or 'high'
- `fuzzy_details`: Membership values for debugging

## Usage

```python
from fuzzy_fall_detector import predict

data = {
    'accel': [
        {'x': 1.2, 'y': -0.5, 'z': 3.8},
        {'x': 1.5, 'y': -0.3, 'z': 4.2}
    ],
    'sound': 75.0  # decibels
}

result = predict(data)
print(result)
# {'fall': True, 'score': 0.82, 'danger_level': 'high', ...}
```
