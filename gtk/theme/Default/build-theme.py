#!/usr/bin/env python3
import os
import re
import subprocess
import sys

sassc, accent, variant, src, out = sys.argv[1:6]
here = os.path.dirname(os.path.abspath(__file__))
gtk3 = variant.startswith("gtk3-")
dark = variant.endswith("dark")
hc = "hc" in variant

css = subprocess.run(
    [sassc, "-M", "-t", "expanded", "-I", here, src],
    check=True, capture_output=True, text=True,
).stdout


def rgb(h):
    h = h.lstrip("#")
    return tuple(int(h[i:i + 2], 16) for i in (0, 2, 4))


def mix(c1, c2, f):
    return tuple(int(round(a * (1 - f) + b * f)) for a, b in zip(c1, c2))


def hexs(c):
    return "#%02x%02x%02x" % c


def layer(name):
    with open(os.path.join(here, "singularity", name)) as f:
        return f.read()


def scope(css):
    out = []
    depth = 0
    start = 0
    for i, ch in enumerate(css):
        if ch == "{":
            if depth == 0:
                head = css[start:i]
                lead = head[:len(head) - len(head.lstrip())]
                head = head.strip()
                if not head.startswith("@"):
                    sels = []
                    for sel in head.split(","):
                        sel = sel.strip()
                        if not sel.startswith(("window", "tooltip", ".background")):
                            sel = ".background " + sel
                        sels.append(sel)
                    head = ",\n".join(sels)
                out.append(lead + head + " ")
                start = i
            depth += 1
        elif ch == "}":
            depth -= 1
            if depth == 0:
                out.append(css[start:i + 1])
                start = i + 1
    out.append(css[start:])
    return "".join(out)


a = rgb(accent)
base = "#242424" if dark else "#f6f5f4"
tbbase = "#1a1a1a" if dark else "#e8e8e8"
tbalpha = 0.75 if dark else 0.85
win_expr = "mix(%s, @accent_color, 0.08)" % base
tb_expr = "mix(%s, mix(%s, @accent_color, 0.05), %s)" % (base, tbbase, tbalpha)
win_tint = hexs(mix(rgb(base), a, 0.08))
tb_tint = hexs(mix(mix(rgb(tbbase), a, 0.05), rgb(base), 0.25))

css = re.sub(
    r"rgba\(\s*%d\s*,\s*%d\s*,\s*%d\s*,\s*([0-9.]+)\s*\)" % a,
    r"alpha(@accent_color, \1)",
    css,
)
css = css.replace(win_tint, win_expr).replace(tb_tint, tb_expr)
css = re.sub(r"#%s" % re.escape(accent.lstrip("#")), "@accent_color", css, flags=re.IGNORECASE)
css = css.replace("assets/scalable/", "assets/")
css = re.sub(r"@keyframes ripple[\w-]*\s*\{(?:[^{}]*\{[^{}]*\})*[^{}]*\}", "", css)
css = re.sub(r"^\s*animation:\s*ripple[^;]*;\n", "", css, flags=re.M)

header = (
    "@define-color accent_color %s;\n"
    "@define-color accent_bg_color @accent_color;\n"
    "@define-color accent_fg_color #ffffff;\n\n"
) % accent

tokens = layer("tokens-%s.css" % ("dark" if dark else "light"))

accent_block = (
    "@define-color accent_bg @accent_color;\n"
    "@define-color accent_fg @accent_fg_color;\n"
    "@define-color window_tint %s;\n"
    "@define-color toolbar_bg %s;\n"
    "@define-color headerbar_bg_color @toolbar_bg;\n"
    "@define-color theme_selected_bg_color @accent_color;\n"
    "@define-color theme_selected_fg_color @accent_fg_color;\n"
    "@define-color selected_bg_color @accent_color;\n"
    "@define-color selected_fg_color @accent_fg_color;\n"
    "@define-color theme_fg_color @text_color;\n"
    "@define-color theme_text_color @text_color;\n"
    "@define-color theme_bg_color @window_bg;\n"
    "@define-color theme_base_color @window_bg;\n"
    "@define-color link_color @accent_color;\n"
) % (win_expr, tb_expr)

parts = [header, css, "\n", tokens, accent_block]
if not gtk3:
    parts.append(scope(layer("widgets.css")))
    parts.append(scope(layer("app-widgets.css")))
    parts.append(scope(layer("integration.css")))
if hc:
    parts.append(layer("high-contrast.css"))

with open(out, "w") as f:
    f.write("".join(parts))
