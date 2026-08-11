import os
import importlib.util
from typing import Callable, Optional
import importlib
import json
import math

BASE_MODELS_DIR = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..', '..', 'models'))


def _find_predict_in_dir(dirpath: str) -> Optional[Callable]:
    # Search for .py files in dir and import the first module that exposes `predict`
    try:
        # prefer explicit shim file if present
        shim = os.path.join(dirpath, 'adapter_shim.py')
        if os.path.isfile(shim):
            # load with a unique module name to avoid import caching collisions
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


def locate_sisfall_predict():
    # look for folders with 'SisFall' or 'sisfall' in name
    if not os.path.isdir(BASE_MODELS_DIR):
        return None
    for name in os.listdir(BASE_MODELS_DIR):
        if 'sisfall' in name.lower() or 'elderly' in name.lower():
            candidate = os.path.join(BASE_MODELS_DIR, name)
            if os.path.isdir(candidate):
                # First try to load a formal PyTorch model from the repo (if available)
                src_dir = os.path.join(candidate, 'src')
                if os.path.isdir(src_dir):
                    model_py = os.path.join(src_dir, 'model.py')
                    infer_py = os.path.join(src_dir, 'infer_serial.py')
                    if os.path.isfile(model_py):
                        try:
                            spec = importlib.util.spec_from_file_location(f'sis_model_{name}', model_py)
                            mod = importlib.util.module_from_spec(spec)
                            spec.loader.exec_module(mod)
                            # look for a saved weights file in repo root or src
                            weights = None
                            for candidate_w in ('best.pt', 'model.pt', 'weights.pt', 'checkpoint.pt'):
                                wpath = os.path.join(candidate, candidate_w)
                                if os.path.isfile(wpath):
                                    weights = wpath
                                    break
                            # if no weights, also check src folder
                            if weights is None:
                                for candidate_w in ('best.pt', 'model.pt', 'weights.pt', 'checkpoint.pt'):
                                    wpath = os.path.join(src_dir, candidate_w)
                                    if os.path.isfile(wpath):
                                        weights = wpath
                                        break

                            if hasattr(mod, 'CNNGRUFall'):
                                import torch
                                # instantiate model
                                model = mod.CNNGRUFall()
                                if weights:
                                    try:
                                        model.load_state_dict(torch.load(weights, map_location='cpu'))
                                    except Exception:
                                        # try direct load
                                        try:
                                            model = torch.load(weights, map_location='cpu')
                                        except Exception:
                                            weights = None
                                model.eval()

                                # prepare a predict wrapper using this model
                                def _predict_from_model(data):
                                    import numpy as np
                                    import torch.nn.functional as F
                                    accel = data.get('accel', [])
                                    # build a (C, T) array; use only accel x,y,z -> 3 channels
                                    xs = [s.get('x', 0.0) for s in accel]
                                    ys = [s.get('y', 0.0) for s in accel]
                                    zs = [s.get('z', 0.0) for s in accel]
                                    arr = np.stack([xs, ys, zs], axis=0)
                                    # model expects (B, C, T); pad/trim to WINDOW if available
                                    window = 256
                                    try:
                                        if os.path.isfile(infer_py):
                                            spec2 = importlib.util.spec_from_file_location(f'infer_cfg_{name}', infer_py)
                                            mod2 = importlib.util.module_from_spec(spec2)
                                            spec2.loader.exec_module(mod2)
                                            window = getattr(mod2, 'WINDOW', window)
                                    except Exception:
                                        pass
                                    C, T = arr.shape
                                    if T < window:
                                        pad = window - T
                                        arr = np.pad(arr, ((0,0),(0,pad)), mode='constant')
                                    elif T > window:
                                        arr = arr[:, :window]
                                    tensor = torch.from_numpy(arr).unsqueeze(0).float()
                                    with torch.no_grad():
                                        out = model(tensor)
                                        probs = F.softmax(out, dim=1).cpu().numpy()[0]
                                    score = float(probs[1]) if probs.shape[0] > 1 else float(probs.max())
                                    thresh = 0.8
                                    try:
                                        if os.path.isfile(infer_py):
                                            spec3 = importlib.util.spec_from_file_location(f'infer_cfg2_{name}', infer_py)
                                            mod3 = importlib.util.module_from_spec(spec3)
                                            spec3.loader.exec_module(mod3)
                                            thresh = getattr(mod3, 'THRESH', thresh)
                                    except Exception:
                                        pass
                                    return {'fall': score >= thresh, 'score': score}

                                return _predict_from_model
                        except Exception:
                            # fall back to shim discovery
                            pass

                p = _find_predict_in_dir(candidate)
                if p:
                    return p
    return None


predict = locate_sisfall_predict()
available = predict is not None
