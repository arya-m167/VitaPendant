#!/usr/bin/env python
import os
import sys
import runpy

# Ensure `backend` is on sys.path so `app` package imports work
this_dir = os.path.dirname(os.path.abspath(__file__))
backend_dir = os.path.abspath(os.path.join(this_dir, '..'))
if backend_dir not in sys.path:
    sys.path.insert(0, backend_dir)

test_path = os.path.join(backend_dir, 'tests', 'test_adapters.py')
if not os.path.exists(test_path):
    print('Test file not found:', test_path)
    sys.exit(1)

print('Running adapter tests via:', test_path)
runpy.run_path(test_path, run_name='__main__')
