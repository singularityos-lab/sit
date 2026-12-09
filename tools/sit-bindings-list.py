#!/usr/bin/env python3

import argparse
import glob
import os
import re
import sys
import xml.etree.ElementTree as ET

CORE = '{http://www.gtk.org/introspection/core/1.0}'
C = '{http://www.gtk.org/introspection/c/1.0}'
GLIB = '{http://www.gtk.org/introspection/glib/1.0}'

parser = argparse.ArgumentParser(description='Write a bindings.list covering every supported item of a GIR namespace')
parser.add_argument('gir')
parser.add_argument('--keep', help='existing bindings.list whose entries stay')
parser.add_argument('--skip-type', action='append', default=[])
parser.add_argument('--package', help='package directory whose hand-written sources win over generated ones')
parser.add_argument('--source-dir', action='append', default=[], help='only items declared under this source directory')
parser.add_argument('--skip-source-dir', action='append', default=[], help='skip items declared under this source directory')
args = parser.parse_args()

root = ET.parse(args.gir).getroot()
space = root.find(CORE + 'namespace')
name = space.get('name')
version = space.get('version')


written_symbols = set()
written_names = set()
if args.package:
    home = os.path.abspath(args.package)
    for path in glob.glob(os.path.join(home, '..', '*', 'src', '*.fn')):
        if os.path.basename(path) == 'generated.fn':
            continue
        source = open(path, encoding='utf-8').read()
        written_symbols.update(re.findall(r'\bas\s+([A-Za-z_][A-Za-z0-9_]*)', source))
        if os.path.samefile(os.path.dirname(os.path.dirname(path)), home):
            written_names.update(re.findall(r'^(?:fn|enum|struct|contract)\s+([A-Za-z_][A-Za-z0-9_]*)', source, re.M))


def pascal(value):
    return ''.join(part[:1].upper() + part[1:] for part in re.split(r'[_:-]', value) if part)


def written(item, owner=None):
    if item.get(C + 'identifier') in written_symbols:
        return True
    name = pascal(item.get('name'))
    if owner is None:
        return name in written_names
    if item.tag == CORE + 'method':
        return False
    return owner + name in written_names


def deprecated(node):
    return node.get('deprecated') == '1' or node.get('introspectable') == '0'


def located(node):
    position = node.find(CORE + 'source-position')
    if position is None:
        position = node.find(CORE + 'doc')
    filename = position.get('filename', '') if position is not None else ''
    if args.source_dir and not filename.startswith(tuple(d.rstrip('/') + '/' for d in args.source_dir)):
        return False
    if filename.startswith(tuple(d.rstrip('/') + '/' for d in args.skip_source_dir)):
        return False
    return True


types = []
calls = []
signals = []
seen = set()


def add(bucket, entry):
    if entry not in seen:
        seen.add(entry)
        bucket.append(entry)


if args.keep:
    for line in open(args.keep, encoding='utf-8'):
        parts = line.split()
        if not parts or parts[0] == 'namespace':
            continue
        bucket = {'type': types, 'call': calls, 'signal': signals}[parts[0]]
        add(bucket, line.strip())

for kind in ('class', 'interface'):
    for node in space.findall(CORE + kind):
        if deprecated(node) or node.get('name') in args.skip_type or not located(node):
            continue
        add(types, 'type ' + node.get('name'))
        for member in ('constructor', 'method', 'function'):
            for item in node.findall(CORE + member):
                if deprecated(item) or item.get('moved-to') or written(item, node.get('name')):
                    continue
                add(calls, 'call ' + item.get(C + 'identifier'))
        for signal in node.findall(GLIB + 'signal'):
            if deprecated(signal):
                continue
            add(signals, 'signal %s %s' % (node.get('name'), signal.get('name')))

LIFETIME = ('ref', 'unref', 'copy', 'free')

for node in space.findall(CORE + 'record'):
    if deprecated(node) or node.get('opaque') != '1' or not node.get(GLIB + 'get-type'):
        continue
    if node.get('name') in args.skip_type or not located(node):
        continue
    add(types, 'type ' + node.get('name'))
    for member in ('constructor', 'method', 'function'):
        for item in node.findall(CORE + member):
            if item.get('name') in LIFETIME or deprecated(item) or item.get('moved-to') or written(item, node.get('name')):
                continue
            add(calls, 'call ' + item.get(C + 'identifier'))

SCALARS = {
    'gint', 'gint32', 'guint', 'guint32', 'gint8', 'guint8', 'gint16', 'guint16',
    'gshort', 'gushort', 'gint64', 'guint64', 'glong', 'gulong', 'goffset', 'gsize',
    'gssize', 'GType', 'gunichar', 'gdouble', 'gfloat',
}


def plain(node):
    fields = node.findall(CORE + 'field')
    if not fields or node.get('opaque') == '1' or node.get('disguised') == '1':
        return False
    for field in fields:
        kind = field.find(CORE + 'type')
        if kind is None or kind.get('name') not in SCALARS:
            return False
    return True


for node in space.findall(CORE + 'record'):
    if deprecated(node) or not plain(node) or node.get('name') in args.skip_type:
        continue
    if node.get('name') in written_names or not located(node):
        continue
    add(types, 'type ' + node.get('name'))

for kind in ('enumeration', 'bitfield'):
    for node in space.findall(CORE + kind):
        if deprecated(node) or node.get('name') in args.skip_type or node.get('name') in written_names or not located(node):
            continue
        add(types, 'type ' + node.get('name'))

for item in space.findall(CORE + 'function'):
    if deprecated(item) or item.get('moved-to') or written(item) or not located(item):
        continue
    add(calls, 'call ' + item.get(C + 'identifier'))

out = sys.stdout
out.write('namespace %s %s\n' % (name, version))
for line in types + calls + signals:
    out.write(line + '\n')
