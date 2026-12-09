#!/usr/bin/env python3

import argparse
import glob
import os
import re
import subprocess
import sys

parser = argparse.ArgumentParser(prog='sit-migrate',
                                 description='Move a source tree written for GTK 4 to SIT')
parser.add_argument('--tables', help='directory with the GTK, GDK and GSK to SIT tables')
parser.add_argument('--git', action='store_true', help='only touch files tracked by git')
parser.add_argument('--list', action='store_true', help='print the changed files')
parser.add_argument('--vapidir', action='append', default=[], help='directory with the vapi files the sources use')
parser.add_argument('roots', nargs='+', metavar='PATH')
args = parser.parse_args()


def default_tables():
    here = os.path.dirname(os.path.realpath(__file__))
    for candidate in (os.path.join(here, 'migrate'),
                      os.path.join(here, '..', 'share', 'sit-1', 'migrate')):
        if os.path.isfile(os.path.join(candidate, 'names.tsv')):
            return candidate
    sys.exit('sit-migrate: cannot find the migration tables, pass --tables')


def load(name):
    table = {}
    with open(os.path.join(tables, name), encoding='utf-8') as source:
        for line in source:
            parts = line.rstrip('\n').split('\t')
            if len(parts) == 2:
                table[parts[0]] = parts[1]
    return table


def load_list(name):
    with open(os.path.join(tables, name), encoding='utf-8') as source:
        return [line.strip() for line in source if line.strip()]


tables = args.tables or default_tables()
names = load('names.tsv')
headers = load('headers.tsv')
css = load('css.tsv')
env = {old: new for old, new in load('env.tsv').items() if not old.endswith('_')}
vala_members = load('members.tsv')
settings_props = sorted(load_list('settings.txt'), key=len, reverse=True)
display_origin = {'Gdk': set(), 'Gsk': set()}
for old, new in names.items():
    if old[:3] in display_origin and '_' not in old and new.startswith('Sit'):
        display_origin[old[:3]].add(new[3:])
display_names = display_origin['Gdk'] | display_origin['Gsk']

layer_c = {
    'gtk_layer_': 'sit_layer_',
    'GTK_LAYER_SHELL_': 'SIT_LAYER_SHELL_',
    'GtkLayerShell': 'SitLayerShell',
}

pixbuf_types = ('Pixbuf', 'InterpType', 'Colorspace', 'PixdataType', 'PixdataDumpType')

gettext_domain = re.compile(r'(["\'])gtk40(["\'])')
c_token = re.compile(r'\b_{0,2}(?:gtk_|Gtk|GTK_|gdk_|Gdk|GDK_|gsk_|Gsk|GSK_)\w*')
css_token = re.compile(r'-gtk-[a-z][a-z0-9-]*')
env_token = re.compile(r'\b(?:GDK|GSK)_[A-Z0-9_]+\b')
zig_include = re.compile(r'@cInclude\("((?:gtk4-layer-shell/)?(?:[gs]tk|gdk|gsk)/[\w/]+\.h|gtk4-layer-shell\.h)"\)')
zig_library = re.compile(r'(linkSystemLibrary\(")gtk4("|-)')
include_any = re.compile(r'#include\s*[<"]((?:gtk|gdk|gsk)/[\w/]+\.h|(?:gtk4-layer-shell/)?gtk4-layer-shell\.h)[>"]')
meson_vala_pkg = re.compile(r'(--pkg[= ])gtk4(-wayland|-unix-print|-x11)?(?![\w-])')
vala_layer = re.compile(r'(?<![\w.])GtkLayerShell\.')
vala_gtk = re.compile(r'(?<![\w.])Gtk\.')
vala_display = re.compile(r'(?<![\w.])(Gdk|Gsk)\.(\w+)')
vala_using = re.compile(r'\busing\s+(Gtk|Gdk|Gsk)\s*;')
vala_member = re.compile(r'\.(add_pixbuf_formats|get_pixbuf_column|set_pixbuf_column)(\s*\()')
vala_cell_pixbuf = re.compile(r'(?<=Sit\.)CellRendererPixbuf\b|(?<![\w.])CellRendererPixbuf\b')
vala_using_twice = re.compile(r'(\busing\s+Sit\s*;)((?:\s*using\s+[\w.]+\s*;)*?)\s*using\s+Sit\s*;')
vala_using_any = re.compile(r'\busing\s+([\w.]+)\s*;')
vala_scope = re.compile(r'(?P<open>\{)|(?P<close>\})|\bnamespace\s+(?P<space>[\w.]+)\s*\{|\b(?:class|struct|enum|interface|errordomain|delegate\s+[\w.<>?]+)\s+(?P<type>\w+)')
vala_pixbuf_use = re.compile(r'(?<![\w.])(?:Pixbuf\w*|InterpType|Colorspace|PixdataType|PixdataDumpType)\b')
vala_literal = re.compile(r'("""[\s\S]*?"""|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|//[^\n]*|/\*[\s\S]*?\*/)')
vala_declared = re.compile(r'\b(?:class|struct|enum|interface|namespace|errordomain|delegate\s+\S+)\s+(\w+)')
vala_using_layer = re.compile(r'\busing\s+GtkLayerShell\s*;')
meson_layer = re.compile(r"dependency\(\s*'gtk4-layer-shell-0'")
meson_dep = re.compile(r"dependency\(\s*'gtk4(-wayland|-unix-print)?'")
quoted_pkg = re.compile(r"(['\"])gtk4(-wayland|-unix-print)?(?=['\" ])")
quoted_gir = re.compile(r"(['\"])(?:Gtk|Gdk|Gsk)-4\.0(['\"])")
quoted_layer = re.compile(r"(['\"])gtk4-layer-shell-0(['\"])")
option_name = re.compile(r"\b(?:get_)?option\(\s*(['\"])[\w-]+\1")
deps_line = re.compile(r'^gtk4(-wayland|-unix-print)?$', re.M)
deps_layer = re.compile(r'^gtk4-layer-shell-0\n?', re.M)
pc_requires = re.compile(r'(?<![\w-])gtk4(-wayland|-unix-print|-x11|-broadway)?(?![\w-])')
cheader = re.compile(r'cheader_filename\s*=\s*"([^"]*)"')
ccode_name = re.compile(r'\b(cname|type_id|cprefix|lower_case_cprefix|ref_function|unref_function|free_function|copy_function|type_cname)\s*=\s*"([^"]*)"')
cmake_pkg = re.compile(r'(?<![\w.+/-])gtk4(-wayland|-unix-print|-x11|-broadway)?(?![\w.+/-])')
cmake_gir = re.compile(r'(?<![\w-])(?:Gtk|Gdk|Gsk)-4\.0(?![\w.])')
ui_class = re.compile(r'((?:class|parent|type-func)=")((?:Gtk|Gdk|Gsk)\w+)(")')


def c_name(match):
    word = match.group(0)
    if word in names:
        return names[word]
    for old, new in layer_c.items():
        if word.startswith(old):
            return new + word[len(old):]
    return word


def sit_header(value):
    if value in headers:
        return headers[value]
    gtk = re.match(r'gtk/((?:\w+/)*)gtk(\w*)\.h$', value)
    if gtk:
        return 'sit/' + gtk.group(1) + 'sit' + gtk.group(2) + '.h'
    if re.match(r'(?:gtk4-layer-shell/)?gtk4-layer-shell\.h$', value):
        return 'sit/sit.h'
    return value


def headers_in(value):
    return ','.join(sit_header(part.strip()) for part in value.split(','))


def display_member(match):
    space, ident = match.group(1), match.group(2)
    if space == 'Gdk' and ident.startswith(pixbuf_types):
        return match.group(0)
    if space == 'Gdk' and ident.startswith('pixbuf_'):
        return match.group(0)
    if ident[0].isupper() and not ident.isupper():
        renamed = names.get(space + ident, 'Sit' + ident)
        return 'Sit.' + renamed[3:] if renamed.startswith('Sit') else match.group(0)
    if ident.isupper():
        renamed = names.get(space.upper() + '_' + ident, 'SIT_' + ident)
        return 'Sit.' + renamed[4:] if renamed.startswith('SIT_') else match.group(0)
    renamed = names.get(space.lower() + '_' + ident, 'sit_' + ident)
    return 'Sit.' + renamed[4:] if renamed.startswith('sit_') else match.group(0)


settings_alternation = '|'.join(re.escape(name) for name in settings_props)
settings_literal = re.compile(r'"gtk-(' + settings_alternation + r')"')
object_call = re.compile(r'\.(?:get|set)\s*\(\s*(?="gtk-(?:' + settings_alternation + r')")')
settings_member = re.compile(r'\.gtk_(' + settings_alternation.replace('-', '_').replace('\\_', '_') + r')\b')
settings_string = re.compile(r'((?:notify\[\s*|notify::|find_property\s*\(\s*|(?:get|set|bind)_property\s*\(\s*(?:[\w.>-]+\s*,\s*)?|g_object_(?:get|set)\s*\(\s*[^,;()]+,\s*)"?)gtk-(' + settings_alternation + r')"')


def object_accessors(text):
    pieces = []
    last = 0
    for match in object_call.finditer(text):
        depth = 0
        end = match.end() - 1
        while end < len(text):
            if text[end] == '(':
                depth += 1
            elif text[end] == ')':
                depth -= 1
                if depth == 0:
                    break
            end += 1
        call = text[match.end():end]
        arguments = call.split(',')
        if len(arguments) < 2 or arguments[1].strip().startswith('"'):
            continue
        pieces.append(text[last:match.end()])
        pieces.append(settings_literal.sub(lambda m: '"sit-' + m.group(1) + '"', call))
        last = end
    pieces.append(text[last:])
    return ''.join(pieces)


def settings_names(text):
    text = settings_string.sub(lambda m: m.group(1) + 'sit-' + m.group(2) + '"', text)
    text = object_accessors(text)
    return settings_member.sub(lambda m: '.sit_' + m.group(1), text)


def common(text):
    text = settings_names(text)
    text = gettext_domain.sub(r'\1sit1\2', text)
    text = css_token.sub(lambda m: css.get(m.group(0), m.group(0)), text)
    return env_token.sub(lambda m: env.get(m.group(0), m.group(0)), text)


def namespaces_of(text):
    found = {}
    stack = []
    depth = 0
    code = vala_literal.sub(' ', text)
    for token in vala_scope.finditer(code):
        if token.group('open'):
            depth += 1
            continue
        if token.group('close'):
            depth -= 1
            while stack and stack[-1][1] > depth:
                stack.pop()
            continue
        current = '.'.join(name for name, _ in stack)
        if token.group('space'):
            full = token.group('space') if not current else current + '.' + token.group('space')
            found.setdefault(current, set()).add(token.group('space').split('.')[0])
            depth += 1
            stack.append((token.group('space'), depth))
            found.setdefault(full, set())
            continue
        found.setdefault(current, set()).add(token.group('type'))
    return found


def learn(path):
    try:
        with open(path, encoding='utf-8') as source:
            for space, members in namespaces_of(source.read()).items():
                declared.setdefault(space, set()).update(members & display_names)
    except (OSError, UnicodeDecodeError):
        pass


def qualify_clashes(text):
    used = vala_using_any.findall(text)
    if not set(used) & {'Gtk', 'Gdk', 'Gsk', 'Sit'}:
        return text
    before = set()
    for space in ('Gdk', 'Gsk'):
        if space in used:
            before |= display_origin[space]
    visible = [space for space in used if space not in ('Gtk', 'Gdk', 'Gsk', 'Sit', 'GtkLayerShell')]
    if 'GLib' not in visible:
        visible.append('GLib')
    enclosing = set()
    for space in namespaces_of(text):
        parts = space.split('.') if space else []
        for index in range(len(parts) + 1):
            enclosing |= declared.get('.'.join(parts[:index]), set())
    owner = {}
    for name in display_names - before - enclosing:
        found = [space for space in visible if name in declared.get(space, ())]
        if len(found) == 1:
            owner[name] = found[0]
    if not owner:
        return text
    word = re.compile(r'(?<![\w.@])(' + '|'.join(sorted(owner, key=len, reverse=True)) + r')\b')
    pieces = []
    for index, piece in enumerate(vala_literal.split(text)):
        if index % 2:
            pieces.append(piece)
        else:
            pieces.append(word.sub(lambda m: owner[m.group(1)] + '.' + m.group(1), piece))
    return ''.join(pieces)


def keep_pixbuf(match, text):
    if match.group(1) == 'Gdk' and vala_pixbuf_use.search(vala_literal.sub(' ', text)):
        return 'using Gdk;\nusing Sit;'
    return 'using Sit;'


def migrate_vala(text):
    text = qualify_clashes(text)
    original = text
    text = vala_using.sub(lambda m: keep_pixbuf(m, original), text)
    text = vala_using_twice.sub(r'\1\2', text)
    text = vala_using_layer.sub('using Sit.LayerShell;', text)
    text = vala_layer.sub('Sit.LayerShell.', text)
    text = common(text)
    text = vala_gtk.sub('Sit.', text)
    text = vala_display.sub(display_member, text)
    text = vala_member.sub(lambda m: '.' + vala_members[m.group(1)] + m.group(2), text)
    text = vala_cell_pixbuf.sub('CellRendererImage', text)
    text = cheader.sub(lambda m: 'cheader_filename = "' + headers_in(m.group(1)) + '"', text)
    return ccode_name.sub(lambda m: m.group(1) + ' = "' + c_token.sub(c_name, m.group(2)) + '"', text)


def migrate_c(text):
    text = include_any.sub(lambda m: '#include <' + sit_header(m.group(1)) + '>', text)
    text = common(text)
    return c_token.sub(c_name, text)


def migrate_zig(text):
    text = zig_include.sub(lambda m: '@cInclude("' + sit_header(m.group(1)) + '")', text)
    text = zig_library.sub(r'\1sit-1\2', text)
    text = common(text)
    return c_token.sub(c_name, text)


def foundation_name(match):
    if match.group(0) in ('Gtk', 'Gdk', 'Gsk'):
        return match.group(0)
    return c_name(match)


def migrate_foundation(text):
    text = common(text)
    return c_token.sub(foundation_name, text)


def migrate_css(text):
    return css_token.sub(lambda m: css.get(m.group(0), m.group(0)), text)


def migrate_ui(text):
    text = common(text)
    return ui_class.sub(lambda m: m.group(1) + names.get(m.group(2), m.group(2)) + m.group(3), text)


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


def migrate_cmake(text):
    text = cmake_gir.sub('Sit-1', text)
    return cmake_pkg.sub(lambda m: 'sit-1' + (m.group(1) or ''), text)


def migrator(path):
    name = os.path.basename(path)
    ext = os.path.splitext(name)[1]
    if ext in ('.vala', '.gs', '.vapi'):
        return migrate_vala
    if ext in ('.c', '.h', '.cc', '.cpp', '.cxx', '.hh', '.hpp', '.m'):
        return migrate_c
    if ext == '.zig':
        return migrate_zig
    if ext == '.fn':
        return migrate_foundation
    if ext == '.css':
        return migrate_css
    if ext in ('.ui', '.blp'):
        return migrate_ui
    if name == 'meson.build':
        return migrate_meson
    if name == 'CMakeLists.txt' or ext == '.cmake':
        return migrate_cmake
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


declared = {}
here = os.path.dirname(os.path.realpath(__file__))
vapidirs = args.vapidir + glob.glob(os.path.join(here, '..', 'share', 'vala*', 'vapi')) + glob.glob('/usr/share/vala*/vapi')
for directory in vapidirs:
    for path in glob.glob(os.path.join(directory, '*.vapi')):
        if not os.path.basename(path).startswith('sit-1'):
            learn(path)
for root in args.roots:
    for path in tracked(root):
        if path.endswith(('.vala', '.gs', '.vapi')) and os.path.isfile(path) and not os.path.islink(path):
            learn(path)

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
