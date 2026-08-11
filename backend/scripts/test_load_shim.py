import importlib.util
import os

base = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', 'models'))
for name in os.listdir(base):
    candidate = os.path.join(base, name)
    shim = os.path.join(candidate, 'adapter_shim.py')
    if os.path.isfile(shim):
        print('Loading shim for', name)
        spec = importlib.util.spec_from_file_location(f'shim_{name}', shim)
        mod = importlib.util.module_from_spec(spec)
        try:
            spec.loader.exec_module(mod)
            print('  has predict:', hasattr(mod, 'predict'))
            if hasattr(mod, 'predict'):
                print('  sample result:', mod.predict({'accel': [{'x':0,'y':0,'z':0},{'x':4,'y':0,'z':0}] }))
        except Exception as e:
            print('  failed to load shim', e)
