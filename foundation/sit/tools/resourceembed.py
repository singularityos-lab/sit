import base64
import sys


def main():
    if len(sys.argv) != 5:
        sys.exit("usage: resourceembed.py OUTPUT FUNCTION INPUT DOC")
    output, name, path, doc = sys.argv[1:5]
    data = open(path, "rb").read()
    text = base64.b64encode(data).decode("ascii")
    chunks = [text[i:i + 96] for i in range(0, len(text), 96)] or [""]
    parts = [chunks[i:i + 256] for i in range(0, len(chunks), 256)]
    lines = ["package sit", ""]
    lines.append(f"/// The size in bytes of {name}.")
    lines.append(f"fn {name}Size() u64 {{ {len(data)} }}")
    lines.append("")
    lines.append(f"/// {doc}, base64 encoded.")
    lines.append(f"fn {name}Base64() String {{")
    lines.append("    " + " + ".join(f"{name}Part{index}()" for index in range(len(parts))))
    lines.append("}")
    for index, part in enumerate(parts):
        lines.append("")
        lines.append(f"fn {name}Part{index}() String {{")
        lines.append("    " + " +\n        ".join("\"" + chunk + "\"" for chunk in part))
        lines.append("}")
    open(output, "w").write("\n".join(lines) + "\n")


main()
