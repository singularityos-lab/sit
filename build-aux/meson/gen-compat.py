#!/usr/bin/env python3

import os
import re
import sys

includedir, libdir, version = sys.argv[1], sys.argv[2], sys.argv[3]

destdir_prefix = os.environ['MESON_INSTALL_DESTDIR_PREFIX']
prefix = os.environ['MESON_INSTALL_PREFIX']

root = os.path.join(destdir_prefix, includedir, 'sit-1')
compat_include = os.path.join(root, 'compat', 'gtk')
compat_pc = os.path.join(destdir_prefix, libdir, 'sit-1', 'compat', 'pkgconfig')

token = re.compile(r'\b(_*)(sit_|Sit|SIT_)(\w+)')
declare = re.compile(r'\b(?:G_DECLARE_(FINAL_TYPE|DERIVABLE_TYPE|INTERFACE)|GDK_DECLARE_INTERNAL_TYPE)\s*\(\s*(\w+)\s*,\s*\w+\s*,\s*(SIT)\s*,\s*(\w+)\s*,')
autoptr = (
    '{}_autoptr', '{}_listautoptr', '{}_slistautoptr', '{}_queueautoptr',
    'glib_auto_cleanup_{}', 'glib_autoptr_clear_{}', 'glib_autoptr_cleanup_{}',
    'glib_autoptr_destroy_{}', 'glib_listautoptr_cleanup_{}',
    'glib_slistautoptr_cleanup_{}', 'glib_queueautoptr_cleanup_{}',
)
gtk_prefix = {'sit_': 'gtk_', 'Sit': 'Gtk', 'SIT_': 'GTK_'}

names = {}
for scan in ('sit', 'unix-print'):
    top = os.path.join(root, scan)
    if not os.path.isdir(top):
        continue
    for dirpath, _, files in os.walk(top):
        for name in files:
            if not name.endswith('.h'):
                continue
            text = open(os.path.join(dirpath, name), encoding='utf-8').read()
            for match in declare.finditer(text):
                kind, type_name, module, obj = match.groups()
                generated = ['{}_{}'.format(module, obj), '{}_IS_{}'.format(module, obj), type_name + 'Class']
                if kind in (None, 'DERIVABLE_TYPE'):
                    generated += ['{}_{}_CLASS'.format(module, obj), '{}_IS_{}_CLASS'.format(module, obj),
                                  '{}_{}_GET_CLASS'.format(module, obj)]
                if kind == 'INTERFACE':
                    generated += ['{}_{}_GET_IFACE'.format(module, obj), type_name + 'Interface']
                for name in generated:
                    head = 'Sit' if name.startswith('Sit') else 'SIT_'
                    names[gtk_prefix[head] + name[len(head):]] = name
            for match in token.finditer(text):
                lead, head, rest = match.groups()
                if lead.startswith('__') and rest.endswith('__'):
                    continue
                if not rest:
                    continue
                names[lead + gtk_prefix[head] + rest] = match.group(0)

for gtk_name, sit_name in list(names.items()):
    if not re.fullmatch(r'Sit[A-Z]\w*', sit_name):
        continue
    for pattern in autoptr:
        names[pattern.format(gtk_name)] = pattern.format(sit_name)

os.makedirs(compat_include, exist_ok=True)
with open(os.path.join(compat_include, 'gtksitcompat.h'), 'w', encoding='utf-8') as out:
    out.write('#pragma once\n\n')
    for gtk_name in sorted(names):
        out.write('#define {} {}\n'.format(gtk_name, names[gtk_name]))

with open(os.path.join(compat_include, 'gtk.h'), 'w', encoding='utf-8') as out:
    out.write('#pragma once\n\n#include <sit/sit.h>\n#include <gtk/gtksitcompat.h>\n')

if os.path.isdir(os.path.join(root, 'unix-print')):
    with open(os.path.join(compat_include, 'gtkunixprint.h'), 'w', encoding='utf-8') as out:
        out.write('#pragma once\n\n#include <sit/sit.h>\n#include <sit/situnixprint.h>\n#include <gtk/gtksitcompat.h>\n')

packages = {'gtk4': 'sit-1'}
pkgconfig = os.path.join(destdir_prefix, libdir, 'pkgconfig')
for name in sorted(os.listdir(pkgconfig)):
    match = re.fullmatch(r'sit-1-([\w-]+)\.pc', name)
    if match:
        packages['gtk4-' + match.group(1)] = 'gtk4 sit-1-' + match.group(1)

os.makedirs(compat_pc, exist_ok=True)
for name, requires in packages.items():
    with open(os.path.join(compat_pc, name + '.pc'), 'w', encoding='utf-8') as out:
        out.write('prefix={}\n'.format(prefix))
        out.write('includedir=${{prefix}}/{}\n\n'.format(includedir))
        out.write('Name: {}\n'.format(name))
        out.write('Description: Build compatibility for sources written for GTK 4, resolved to SIT\n')
        out.write('Version: {}\n'.format(version))
        out.write('Requires: {}\n'.format(requires))
        out.write('Cflags: -I${includedir}/sit-1/compat\n')
