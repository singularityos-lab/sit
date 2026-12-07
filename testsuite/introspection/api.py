#! /usr/bin/env python3

import sys

try:
    import gi
except ImportError:
    sys.exit(77) # skip this test, gi module is not available

gi.require_version('Sit', '4.0')

from gi.repository import Sit

assert isinstance(Sit.INVALID_LIST_POSITION, int), 'Sit.INVALID_LIST_POSITION is not an int'
