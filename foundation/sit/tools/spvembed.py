import base64
import sys


def main():
    output = sys.argv[1]
    lines = ["package sit", ""]
    for spec in sys.argv[2:]:
        name, path = spec.split("=", 1)
        data = open(path, "rb").read()
        if len(data) % 4 != 0:
            sys.exit(f"{path}: SPIR-V size is not a multiple of 4")
        encoded = base64.b64encode(data).decode("ascii")
        chunks = [encoded[i:i + 96] for i in range(0, len(encoded), 96)]
        parts = [chunks[i:i + 192] for i in range(0, len(chunks), 192)]
        lines.append(f"fn {name}Spirv() String {{")
        lines.append("    " + " + ".join(f"{name}Part{index}()" for index in range(len(parts))))
        lines.append("}")
        lines.append("")
        for index, part in enumerate(parts):
            lines.append(f"fn {name}Part{index}() String {{")
            lines.append("    \"" + "\" +\n        \"".join(part) + "\"")
            lines.append("}")
            lines.append("")
    open(output, "w").write("\n".join(lines).rstrip() + "\n")


main()
