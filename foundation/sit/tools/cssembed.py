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


def main():
    output = sys.argv[1]
    entries = []
    for spec in sys.argv[2:]:
        prefix, directory = spec.split("=", 1)
        for name in sorted(os.listdir(directory)):
            if not name.endswith(".css"):
                continue
            data = open(os.path.join(directory, name), encoding="utf-8").read()
            entries.append((prefix + "/" + name, data))
    lines = ["package sit", ""]
    lines.append("/// The stylesheets compiled into sit, by resource path.")
    lines.append("fn themeResource(path String) Option<String> {")
    for path, data in entries:
        lines.append(f"    if path == \"{path}\" return .Some({literal(data)})")
    lines.append("    .None")
    lines.append("}")
    open(output, "w").write("\n".join(lines) + "\n")


main()
