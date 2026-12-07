#!/usr/bin/env python3

import os
import shutil

from pathlib import PurePath


stylesheets = [
    'gtk/theme/Default/Default-light.css',
    'gtk/theme/Default/Default-dark.css',
    'gtk/theme/Default/Default-hc.css',
    'gtk/theme/Default/Default-hc-dark.css',
]

references = [
    'docs/reference/gtk/gtk4',
    'docs/reference/gsk/gsk4',
    'docs/reference/gdk/gdk4',
    'docs/reference/gdk/gdk4-wayland',
    'docs/reference/gdk/gdk4-x11',
]

sourceroot = os.environ.get('MESON_SOURCE_ROOT')
buildroot = os.environ.get('MESON_BUILD_ROOT')
distroot = os.environ.get('MESON_DIST_ROOT')

for stylesheet in stylesheets:
    shutil.copyfile(PurePath(buildroot, stylesheet), PurePath(distroot, stylesheet))

for reference in references:
    src_path = os.path.join(buildroot, reference)
    if os.path.isdir(src_path):
        dst_path = os.path.join(distroot, reference)
        shutil.copytree(src_path, dst_path)
