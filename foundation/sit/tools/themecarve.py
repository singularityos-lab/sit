import re
import sys

SIDES = ["top", "right", "bottom", "left"]
SHORTHANDS = {
    "font": ["font-family", "font-style", "font-variant-caps", "font-weight", "font-stretch", "font-size"],
    "margin": ["margin-" + side for side in SIDES],
    "padding": ["padding-" + side for side in SIDES],
    "border-width": ["border-%s-width" % side for side in SIDES],
    "border-radius": ["border-top-left-radius", "border-top-right-radius", "border-bottom-right-radius", "border-bottom-left-radius"],
    "border-color": ["border-%s-color" % side for side in SIDES],
    "border-style": ["border-%s-style" % side for side in SIDES],
    "border-image": ["border-image-source", "border-image-slice", "border-image-width", "border-image-repeat"],
    "border": ["border-%s-width" % side for side in SIDES] + ["border-%s-style" % side for side in SIDES] + ["border-%s-color" % side for side in SIDES] + ["border-image-source", "border-image-slice", "border-image-width", "border-image-repeat"],
    "outline": ["outline-width", "outline-style", "outline-color"],
    "background": ["background-image", "background-position", "background-size", "background-repeat", "background-clip", "background-origin", "background-color"],
    "transition": ["transition-property", "transition-duration", "transition-delay", "transition-timing-function"],
    "animation": ["animation-name", "animation-iteration-count", "animation-duration", "animation-delay", "animation-timing-function", "animation-direction", "animation-fill-mode"],
    "text-decoration": ["text-decoration-line", "text-decoration-style", "text-decoration-color"],
    "font-variant": ["font-variant-ligatures", "font-variant-position", "font-variant-caps", "font-variant-numeric", "font-variant-alternates", "font-variant-east-asian"],
}
for side in SIDES:
    SHORTHANDS["border-" + side] = ["border-%s-width" % side, "border-%s-style" % side, "border-%s-color" % side]


def strip_comments(css):
    return re.sub(r"/\*.*?\*/", "", css, flags=re.S)


def split_top(css):
    items = []
    depth = 0
    start = 0
    i = 0
    while i < len(css):
        c = css[i]
        if c == "{":
            depth += 1
        elif c == "}":
            depth -= 1
            if depth == 0:
                items.append(css[start:i + 1])
                start = i + 1
        elif c == ";" and depth == 0:
            items.append(css[start:i + 1])
            start = i + 1
        i += 1
    rest = css[start:].strip()
    if rest:
        items.append(rest)
    return [item.strip() for item in items if item.strip()]


def split_selectors(text):
    parts = []
    depth = 0
    current = ""
    for c in text:
        if c in "([":
            depth += 1
        elif c in ")]":
            depth -= 1
        if c == "," and depth == 0:
            parts.append(current)
            current = ""
            continue
        current += c
    parts.append(current)
    return [norm(p) for p in parts if p.strip()]


def norm(selector):
    selector = re.sub(r"\s+", " ", selector.strip())
    selector = re.sub(r"\s*([>+~])\s*", r" \1 ", selector)
    return selector


def split_declarations(body):
    decls = []
    depth = 0
    current = ""
    for c in body:
        if c == "(":
            depth += 1
        elif c == ")":
            depth -= 1
        if c == ";" and depth == 0:
            if current.strip():
                decls.append(current.strip())
            current = ""
            continue
        current += c
    if current.strip():
        decls.append(current.strip())
    out = []
    for d in decls:
        if ":" not in d:
            continue
        name, value = d.split(":", 1)
        out.append((name.strip().lower(), value.strip()))
    return out


def parse_rules(css):
    rules = []
    for item in split_top(strip_comments(css)):
        if item.startswith("@") or "{" not in item:
            rules.append(("raw", item))
            continue
        head, body = item.split("{", 1)
        body = body.rsplit("}", 1)[0]
        rules.append(("rule", split_selectors(head), split_declarations(body)))
    return rules


def overrides(sheets):
    covered = {}
    for css in sheets:
        for rule in parse_rules(css):
            if rule[0] != "rule":
                continue
            for selector in rule[1]:
                props = covered.setdefault(selector, set())
                for name, _ in rule[2]:
                    if name == "all":
                        props.add("*")
                        continue
                    props.add(name)
                    for longhand in SHORTHANDS.get(name, []):
                        props.add(longhand)
    return covered


def covered_by(name, gone):
    if "*" in gone:
        return True
    if name in gone:
        return True
    longhands = SHORTHANDS.get(name)
    if not longhands:
        return False
    return all(longhand in gone for longhand in longhands)


def carve(default_css, covered):
    out = []
    kept_decls = 0
    dropped_decls = 0
    for rule in parse_rules(default_css):
        if rule[0] == "raw":
            out.append(rule[1])
            continue
        selectors, decls = rule[1], rule[2]
        groups = {}
        order = []
        for selector in selectors:
            gone = covered.get(selector, set())
            kept = tuple((n, v) for n, v in decls if not covered_by(n, gone))
            dropped_decls += len(decls) - len(kept)
            if not kept:
                continue
            if kept not in groups:
                groups[kept] = []
                order.append(kept)
            groups[kept].append(selector)
        for kept in order:
            kept_decls += len(kept)
            body = " ".join("%s: %s;" % (n, v) for n, v in kept)
            out.append("%s { %s }" % (", ".join(groups[kept]), body))
    return "\n\n".join(out) + "\n", kept_decls, dropped_decls


def main():
    default_path, output = sys.argv[1], sys.argv[2]
    sheets = [open(path).read() for path in sys.argv[3:]]
    covered = overrides(sheets)
    carved, kept, dropped = carve(open(default_path).read(), covered)
    open(output, "w").write(carved)
    print(output, "kept", kept, "dropped", dropped, "bytes", len(carved))


main()
