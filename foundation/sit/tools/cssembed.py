import base64
import os
import sys


def literal(data):
    out = []
    for ch in data:
        if ch == "\\":
            out.append("\\\\")
        elif ch == "\"":
            out.append("\\\"")
        elif ch == "\n":
            out.append("\\n")
        elif ch == "\r":
            out.append("\\r")
        elif ch == "\t":
            out.append("\\t")
        else:
            out.append(ch)
    return "\"" + "".join(out) + "\""


def encoded(data):
    text = base64.b64encode(data).decode("ascii")
    chunks = [text[i:i + 96] for i in range(0, len(text), 96)] or [""]
    return " +\n        ".join("\"" + chunk + "\"" for chunk in chunks)


def main():
    output = sys.argv[1]
    entries = []
    assets = []
    for spec in sys.argv[2:]:
        prefix, directory = spec.split("=", 1)
        for name in sorted(os.listdir(directory)):
            if not name.endswith(".css"):
                continue
            data = open(os.path.join(directory, name), encoding="utf-8").read()
            entries.append((prefix + "/" + name, data))
        folder = os.path.join(directory, "assets")
        if os.path.isdir(folder):
            for root, dirs, files in os.walk(folder):
                dirs.sort()
                for name in sorted(files):
                    path = os.path.join(root, name)
                    relative = os.path.relpath(path, directory).replace(os.sep, "/")
                    assets.append((prefix + "/" + relative, open(path, "rb").read()))
    lines = ["package sit", ""]
    lines.append("/// The stylesheets compiled into sit, by resource path.")
    lines.append("fn themeResource(path String) Option<String> {")
    for path, data in entries:
        lines.append(f"    if path == \"{path}\" return .Some({literal(data)})")
    lines.append("    .None")
    lines.append("}")
    lines.append("")
    lines.append("/// The images compiled into sit next to its stylesheets, base64 encoded, by resource path.")
    lines.append("fn themeAssetBase64(path String) Option<String> {")
    for index, (path, data) in enumerate(assets):
        lines.append(f"    if path == \"{path}\" return .Some(themeAsset{index}())")
    lines.append("    .None")
    lines.append("}")
    for index, (path, data) in enumerate(assets):
        lines.append("")
        lines.append(f"fn themeAsset{index}() String {{")
        lines.append("    " + encoded(data))
        lines.append("}")
    open(output, "w").write("\n".join(lines) + "\n")


main()
