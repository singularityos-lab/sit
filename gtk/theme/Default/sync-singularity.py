#!/usr/bin/env python3
import json
import os
import re
import shutil
import sys

root = sys.argv[1]
src = os.path.join(root, "src", "style")
out = os.path.join(os.path.dirname(os.path.abspath(__file__)), "singularity")

FILES = [
    "style.css",
    "style.dark.css",
    "style.light.css",
    "button-defaults.css",
    "singularity-button.css",
    "high-contrast.css",
    "accent.css",
    "accent-switch.css",
]

if os.path.isdir(out):
    shutil.rmtree(out)
os.makedirs(out)

for name in FILES:
    shutil.copyfile(os.path.join(src, name), os.path.join(out, name))

with open(os.path.join(src, "style_manager.vala")) as f:
    vala = f.read()


def pick(pattern):
    return re.search(pattern, vala).groups()


accent, = pick(r'public string accent_hex \{[^}]*default = "(#[0-9a-fA-F]{6})"')
accent_fg, = pick(r'public string accent_fg_hex \{[^}]*default = "(#[0-9a-fA-F]{6})"')
base_dark, base_light = pick(r'string base_bg\s*= dark \? "(#\w+)" : "(#\w+)"')
tb_dark, tb_light = pick(r'string toolbar_base = dark \? "(#\w+)" : "(#\w+)"')
tba_dark, tba_light = pick(r'double toolbar_alpha = dark \? ([0-9.]+) : ([0-9.]+)')

defaults = {
    "accent": accent,
    "accent_fg": accent_fg,
    "dark": {"base": base_dark, "toolbar": tb_dark, "toolbar_alpha": tba_dark},
    "light": {"base": base_light, "toolbar": tb_light, "toolbar_alpha": tba_light},
}

with open(os.path.join(out, "defaults.json"), "w") as f:
    json.dump(defaults, f, indent=2)
    f.write("\n")
