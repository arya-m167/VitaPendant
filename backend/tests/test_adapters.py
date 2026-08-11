import json
from app.models import adapters
from app.models import model_wrapper


def test_adapters_discovery():
    sis = adapters.sisfall_adapter
    mic = adapters.microcontroller_adapter
    print('SisFall adapter available:', getattr(sis, 'available', False))
    print('Microcontroller adapter available:', getattr(mic, 'available', False))


def test_model_wrapper_predict():
    sample = {
        "accel": [{"x": 0.0, "y": 0.0, "z": 3.2}],
        "heart_rate": 72.0,
        "audio_features": [0.5]
    }
    out = model_wrapper.predict(sample)
    print('model_wrapper.predict ->', json.dumps(out))
    assert isinstance(out, dict) and 'fall' in out


if __name__ == '__main__':
    test_adapters_discovery()
    test_model_wrapper_predict()
