import sys
import os

# Ensure backend package is importable
root = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
if root not in sys.path:
    sys.path.insert(0, root)

import importlib
from app.models.adapters import sisfall_adapter, microcontroller_adapter


def main():
    # reload to pick up any newly added shim files during development
    importlib.reload(sisfall_adapter)
    importlib.reload(microcontroller_adapter)
    print('SisFall adapter available:', sisfall_adapter.available)
    print('Microcontroller adapter available:', microcontroller_adapter.available)

if __name__ == '__main__':
    main()
