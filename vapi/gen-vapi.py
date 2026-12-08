import re
import sys

source, target = sys.argv[1], sys.argv[2]

text = open(source, encoding='utf-8').read()


def token(value):
    value = re.sub(r'\b(_?)gtk_', r'\1sit_', value)
    value = re.sub(r'\b(_?)Gtk', r'\1Sit', value)
    value = re.sub(r'\b(_?_?)GTK_', r'\1SIT_', value)
    value = re.sub(r'\bgtk/gtkunixprint\.h\b', 'sit/situnixprint.h', value)
    value = re.sub(r'\bgtk/gtk\.h\b', 'sit/sit.h', value)
    value = re.sub(r'\bgtk/gtk(\w+\.h)\b', r'sit/sit\1', value)
    value = re.sub(r'\bgtk/', 'sit/', value)
    return value


def quoted(match):
    return '"' + token(match.group(1)) + '"'


text = re.sub(r'"([^"\n]*)"', quoted, text)
text = re.sub(r'\bGtk\.', 'Sit.', text)
text = re.sub(r'\bnamespace Gtk\b', 'namespace Sit', text)
text = text.replace('gir_namespace = "Sit", gir_version = "4.0"', 'gir_namespace = "Sit", gir_version = "1"')

for extra in sys.argv[3:]:
    text += '\n' + open(extra, encoding='utf-8').read()

open(target, 'w', encoding='utf-8').write(text)
