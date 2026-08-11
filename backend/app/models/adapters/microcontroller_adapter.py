import os
import importlib.util
from typing import Callable, Optional

BASE_MODELS_DIR = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..', '..', 'models'))


def _find_predict_in_dir(dirpath: str) -> Optional[Callable]:
    try:
        # prefer explicit shim file if present
        shim = os.path.join(dirpath, 'adapter_shim.py')
        if os.path.isfile(shim):
            mod_name = f"adapter_shim_{os.path.basename(dirpath)}"
            spec = importlib.util.spec_from_file_location(mod_name, shim)
            mod = importlib.util.module_from_spec(spec)
            spec.loader.exec_module(mod)
            if hasattr(mod, 'predict'):
                return getattr(mod, 'predict')
        for fname in os.listdir(dirpath):
            if not fname.endswith('.py'):
                continue
            full = os.path.join(dirpath, fname)
            try:
                spec = importlib.util.spec_from_file_location(fname[:-3], full)
                mod = importlib.util.module_from_spec(spec)
                spec.loader.exec_module(mod)
                if hasattr(mod, 'predict'):
                    return getattr(mod, 'predict')
            except Exception:
                continue
    except Exception:
        return None
    return None


def locate_microcontroller_predict():
    if not os.path.isdir(BASE_MODELS_DIR):
        return None
    for name in os.listdir(BASE_MODELS_DIR):
        if 'microcontroller' in name.lower() or 'final-project' in name.lower():
            candidate = os.path.join(BASE_MODELS_DIR, name)
            if os.path.isdir(candidate):
                p = _find_predict_in_dir(candidate)
                if p:
                    return p
    return None


predict = locate_microcontroller_predict()
available = predict is not None
