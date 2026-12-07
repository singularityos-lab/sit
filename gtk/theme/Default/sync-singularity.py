#!/usr/bin/env python3
import os
import re
import sys

src = os.path.join(sys.argv[1], "src", "style")
here = os.path.dirname(os.path.abspath(__file__))
out = os.path.join(here, "singularity")
os.makedirs(out, exist_ok=True)


def read(name):
    with open(os.path.join(src, name)) as f:
        return f.read()


def strip_comments(css):
    css = re.sub(r"/\*.*?\*/", "", css, flags=re.S)
    return "\n".join(line.rstrip() for line in css.splitlines() if line.strip()) + "\n"


def write(name, text):
    with open(os.path.join(out, name), "w") as f:
        f.write(text)


for variant in ("dark", "light"):
    write("tokens-%s.css" % variant, strip_comments(read("style.%s.css" % variant)))

style = read("style.css")
start = style.index("/* Base GTK4 widget reset")
end = style.index("/* End base GTK4 widget reset */")
widgets = style[start:end].replace("/* @button-defaults */", read("button-defaults.css"))
write("widgets.css", strip_comments(widgets))
STANDARD = {
    "suggested-action", "destructive-action", "flat", "circular", "pill",
    "error", "warning", "success", "heading", "title", "subtitle", "caption",
    "dim-label", "image-button", "text-button", "view", "combo", "linked",
    "menu", "osd", "toolbar", "card", "frame", "boxed-list",
    "navigation-sidebar", "horizontal", "vertical", "top", "bottom", "left",
    "right",
}


def rules(css):
    depth = 0
    start = 0
    for i, ch in enumerate(css):
        if ch == "{":
            if depth == 0:
                head = css[start:i].strip()
                body_start = i + 1
            depth += 1
        elif ch == "}":
            depth -= 1
            if depth == 0:
                yield head, css[body_start:i]
                start = i + 1


def scoped(css):
    out = []
    for head, body in rules(css):
        if head.startswith("@"):
            continue
        keep = []
        for sel in head.split(","):
            sel = sel.strip()
            if not sel.startswith(".singularity "):
                continue
            rest = sel[len(".singularity "):]
            if "#" in rest or "singularity" in rest:
                continue
            if all(c in STANDARD for c in re.findall(r"\.([\w-]+)", rest)):
                keep.append(rest)
        if keep:
            out.append(",\n".join(keep) + " {" + body.rstrip() + "\n}\n")
    return "".join(out)


write("app-widgets.css", strip_comments(scoped(re.sub(r"/\*.*?\*/", "", style, flags=re.S))))
write("high-contrast.css", strip_comments(read("high-contrast.css")))
