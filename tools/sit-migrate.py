#!/usr/bin/env python3

import argparse
import os
import re
import subprocess
import sys

parser = argparse.ArgumentParser(prog='sit-migrate',
                                 description='Move a source tree written for GTK 4 to SIT')
parser.add_argument('--defs', help='gtksitcompat.h with the GTK to SIT names')
parser.add_argument('--git', action='store_true', help='only touch files tracked by git')
parser.add_argument('--list', action='store_true', help='print the changed files')
parser.add_argument('roots', nargs='+', metavar='PATH')
args = parser.parse_args()

defs_path = args.defs
if not defs_path:
    here = os.path.dirname(os.path.realpath(__file__))
    defs_path = os.path.join(here, '..', 'include', 'sit-1', 'compat', 'gtk', 'gtksitcompat.h')

names = {}
with open(defs_path, encoding='utf-8') as defs:
    for line in defs:
        parts = line.split()
        if len(parts) == 3 and parts[0] == '#define':
            names[parts[1]] = parts[2]

layer_c = {
    'gtk_layer_': 'sit_layer_',
    'GTK_LAYER_SHELL_': 'SIT_LAYER_SHELL_',
    'GtkLayerShell': 'SitLayerShell',
}

gettext_domain = re.compile(r'(["\'])gtk40(["\'])')
c_token = re.compile(r'\b_{0,2}(?:gtk_|Gtk|GTK_)\w*')
zig_include = re.compile(r'@cInclude\("((?:gtk4-layer-shell/)?(?:gtk/(?:\w+/)*gtk\w*|gtk4-layer-shell)\.h)"\)')
zig_library = re.compile(r'(linkSystemLibrary\(")gtk4("|-)')
include_gtk = re.compile(r'#include\s*[<"]gtk/((?:\w+/)*)gtk(\w*)\.h[>"]')
meson_vala_pkg = re.compile(r'(--pkg[= ])gtk4(-wayland|-unix-print|-x11)?(?![\w-])')
include_layer = re.compile(r'#include\s*[<"](?:gtk4-layer-shell/)?gtk4-layer-shell\.h[>"]')
vala_layer = re.compile(r'(?<![\w.])GtkLayerShell\.')
vala_ns = re.compile(r'(?<![\w.])Gtk\.')
vala_using = re.compile(r'\busing\s+Gtk\s*;')
vala_using_layer = re.compile(r'\busing\s+GtkLayerShell\s*;')
meson_layer = re.compile(r"dependency\(\s*'gtk4-layer-shell-0'")
meson_dep = re.compile(r"dependency\(\s*'gtk4(-wayland|-unix-print)?'")
quoted_pkg = re.compile(r"(['\"])gtk4(-wayland|-unix-print)?(?=['\" ])")
quoted_gir = re.compile(r"(['\"])Gtk-4\.0(['\"])")
quoted_layer = re.compile(r"(['\"])gtk4-layer-shell-0(['\"])")
option_name = re.compile(r"\b(?:get_)?option\(\s*(['\"])[\w-]+\1")
deps_line = re.compile(r'^gtk4(-wayland|-unix-print)?$', re.M)
deps_layer = re.compile(r'^gtk4-layer-shell-0\n?', re.M)
pc_requires = re.compile(r'(?<![\w-])gtk4(-wayland|-unix-print|-x11|-broadway)?(?![\w-])')
cheader = re.compile(r'cheader_filename\s*=\s*"([^"]*)"')
ccode_name = re.compile(r'\b(cname|type_id|cprefix|lower_case_cprefix|ref_function|unref_function|free_function|copy_function|type_cname)\s*=\s*"([^"]*)"')


def c_name(match):
    word = match.group(0)
    if word in names:
        return names[word]
    for old, new in layer_c.items():
        if word.startswith(old):
            return new + word[len(old):]
    return word


def sit_header(value):
    value = re.sub(r'\bgtk/((?:\w+/)*)gtk(\w*)\.h\b', r'sit/\1sit\2.h', value)
    return re.sub(r'\b(?:gtk4-layer-shell/)?gtk4-layer-shell\.h\b', 'sit/sit.h', value)


def migrate_vala(text):
    text = vala_using.sub('using Sit;', text)
    text = vala_using_layer.sub('using Sit.LayerShell;', text)
    text = vala_layer.sub('Sit.LayerShell.', text)
    text = gettext_domain.sub(r'\1sit1\2', text)
    text = vala_ns.sub('Sit.', text)
    text = cheader.sub(lambda m: 'cheader_filename = "' + sit_header(m.group(1)) + '"', text)
    return ccode_name.sub(lambda m: m.group(1) + ' = "' + c_token.sub(c_name, m.group(2)) + '"', text)


def migrate_c(text):
    text = include_gtk.sub(lambda m: '#include <sit/' + m.group(1) + 'sit' + m.group(2) + '.h>', text)
    text = include_layer.sub('#include <sit/sit.h>', text)
    text = gettext_domain.sub(r'\1sit1\2', text)
    return c_token.sub(c_name, text)


def migrate_zig(text):
    text = zig_include.sub(lambda m: '@cInclude("' + sit_header(m.group(1)) + '")', text)
    text = zig_library.sub(r'\1sit-1\2', text)
    text = gettext_domain.sub(r'\1sit1\2', text)
    return c_token.sub(c_name, text)


def migrate_foundation(text):
    text = gettext_domain.sub(r'\1sit1\2', text)
    return c_token.sub(c_name, text)


def migrate_meson(text):
    kept = {}

    def keep(match):
        key = '\0%d\0' % len(kept)
        kept[key] = match.group(0)
        return key

    text = option_name.sub(keep, text)
    text = meson_vala_pkg.sub(lambda m: m.group(1) + 'sit-1' + (m.group(2) or ''), text)
    text = meson_layer.sub("dependency('sit-1'", text)
    text = meson_dep.sub(lambda m: "dependency('sit-1" + (m.group(1) or '') + "'", text)
    text = quoted_layer.sub(r'\1sit-1\2', text)
    text = quoted_gir.sub(r'\1Sit-1\2', text)
    text = quoted_pkg.sub(lambda m: m.group(1) + 'sit-1' + (m.group(2) or ''), text)
    for key, value in kept.items():
        text = text.replace(key, value)
    return text


def migrate_deps(text):
    text = deps_layer.sub('', text)
    return deps_line.sub(lambda m: 'sit-1' + (m.group(1) or ''), text)


def migrate_pc(text):
    lines = text.split('\n')
    for index, line in enumerate(lines):
        if re.match(r'Requires(?:\.private)?\s*:', line):
            lines[index] = pc_requires.sub(lambda m: 'sit-1' + (m.group(1) or ''), line)
    return '\n'.join(lines)


def migrator(path):
    name = os.path.basename(path)
    ext = os.path.splitext(name)[1]
    if ext in ('.vala', '.gs'):
        return migrate_vala
    if ext == '.vapi':
        return migrate_vala
    if ext in ('.c', '.h', '.cc', '.cpp', '.cxx', '.hh', '.hpp', '.m'):
        return migrate_c
    if ext == '.zig':
        return migrate_zig
    if ext == '.fn':
        return migrate_foundation
    if name == 'meson.build':
        return migrate_meson
    if ext == '.deps':
        return migrate_deps
    if ext == '.pc' or name.endswith('.pc.in'):
        return migrate_pc
    return None


def tracked(root):
    if os.path.isfile(root):
        return [root]
    if args.git:
        listing = subprocess.check_output(['git', '-C', root, 'ls-files', '-z'])
        return [os.path.join(root, f) for f in listing.decode().split('\0') if f]
    found = []
    for dirpath, dirnames, filenames in os.walk(root):
        dirnames[:] = [d for d in dirnames if d != '.git']
        found.extend(os.path.join(dirpath, f) for f in filenames)
    return found


changed = []
for root in args.roots:
    base = root if os.path.isdir(root) else os.path.dirname(root)
    for path in tracked(root):
        if os.path.islink(path) or not os.path.isfile(path):
            continue
        convert = migrator(path)
        if not convert:
            continue
        try:
            with open(path, encoding='utf-8') as source:
                text = source.read()
        except UnicodeDecodeError:
            continue
        result = convert(text)
        if result == text:
            continue
        with open(path, 'w', encoding='utf-8') as target:
            target.write(result)
        changed.append(os.path.relpath(path, base))

if args.list:
    for path in changed:
        print(path)
print('{} files moved to SIT'.format(len(changed)), file=sys.stderr)
