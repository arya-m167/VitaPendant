import os
import sys
root = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
if root not in sys.path:
    sys.path.insert(0, root)

models_dir = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', 'models'))
print('Resolved models_dir:', models_dir)
if not os.path.isdir(models_dir):
    print('Models dir missing')
else:
    for name in os.listdir(models_dir):
        p = os.path.join(models_dir, name)
        if os.path.isdir(p):
            print('Model folder:', name)
            for f in os.listdir(p):
                print('  ', f)
            shim = os.path.join(p, 'adapter_shim.py')
            print('  adapter_shim exists:', os.path.isfile(shim))
