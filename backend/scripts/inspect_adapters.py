import os
import importlib.util

BASE='backend/models'
print('BASE exists', os.path.isdir(BASE))
print('children:', os.listdir(BASE))
dirpath = os.path.join(BASE, 'Elderly-Fall-Detection-using-AI-SisFall-Dataset-')
print('target dir:', dirpath)
print('files:', os.listdir(dirpath))
full = os.path.join(dirpath, 'adapter_shim.py')
print('shim path exists:', os.path.exists(full))
spec = importlib.util.spec_from_file_location('shim', full)
mod = importlib.util.module_from_spec(spec)
spec.loader.exec_module(mod)
print('loaded shim has predict:', hasattr(mod, 'predict'))
print('shim.predict sample ->', mod.predict({'accel':[{'x':0,'y':0,'z':3.2}]}))
