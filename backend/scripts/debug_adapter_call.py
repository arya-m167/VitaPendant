import sys
import os
root = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
if root not in sys.path:
    sys.path.insert(0, root)

from app.models.adapters import sisfall_adapter, microcontroller_adapter
import importlib
importlib.reload(sisfall_adapter)
importlib.reload(microcontroller_adapter)

print('Calling locate_sisfall_predict directly:')
try:
    p = sisfall_adapter.locate_sisfall_predict()
    print('  result callable:', callable(p))
except Exception as e:
    print('  error:', e)

print('Calling locate_microcontroller_predict directly:')
try:
    p2 = microcontroller_adapter.locate_microcontroller_predict()
    print('  result callable:', callable(p2))
except Exception as e:
    print('  error:', e)
