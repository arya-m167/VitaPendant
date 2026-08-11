import sys
import os
root = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
if root not in sys.path:
    sys.path.insert(0, root)

from app.models import model_wrapper

sample = {
    'accel': [
        {'x': 0.0, 'y': 0.0, 'z': 1.0},
        {'x': 3.5, 'y': 0.0, 'z': 0.0},
    ]
}

def main():
    res = model_wrapper.predict(sample)
    print('predict ->', res)

if __name__ == '__main__':
    main()
