import base64
import struct
import sys
import unicodedata


def encoded_function(name, doc, data):
    text = base64.b64encode(data).decode("ascii")
    chunks = [text[i:i + 96] for i in range(0, len(text), 96)] or [""]
    parts = [chunks[i:i + 256] for i in range(0, len(chunks), 256)]
    lines = [f"/// {line}" for line in doc]
    lines.append(f"fn {name}() String {{")
    lines.append("    " + " + ".join(f"{name}Part{index}()" for index in range(len(parts))))
    lines.append("}")
    for index, part in enumerate(parts):
        lines.append("")
        lines.append(f"fn {name}Part{index}() String {{")
        lines.append("    " + " +\n        ".join("\"" + chunk + "\"" for chunk in part))
        lines.append("}")
    return lines


def table(entries):
    words = []
    for code, values in entries:
        words.append(code)
        words.append(len(values))
        words.extend(values)
    return struct.pack(f"<{len(words)}I", *words), len(entries)


def casefold_entries():
    entries = []
    for code in range(0x110000):
        if 0xD800 <= code <= 0xDFFF:
            continue
        folded = chr(code).casefold()
        if folded != chr(code):
            entries.append((code, [ord(c) for c in folded]))
    return entries


def lowercase_entries():
    entries = []
    for code in range(0x110000):
        if 0xD800 <= code <= 0xDFFF:
            continue
        if unicodedata.category(chr(code)) not in ("Lu", "Lt"):
            continue
        lowered = chr(code).lower()
        if lowered != chr(code):
            entries.append((code, [ord(c) for c in lowered]))
    return entries


def uppercase_entries():
    entries = []
    for code in range(0x110000):
        if 0xD800 <= code <= 0xDFFF:
            continue
        if unicodedata.category(chr(code)) not in ("Ll", "Lt"):
            continue
        uppered = chr(code).upper()
        if uppered != chr(code):
            entries.append((code, [ord(c) for c in uppered]))
    return entries


def simple_uppercase_entries():
    entries = []
    for code in range(0x110000):
        if 0xD800 <= code <= 0xDFFF:
            continue
        if unicodedata.category(chr(code)) not in ("Ll", "Lt"):
            continue
        uppered = chr(code).upper()
        if uppered == chr(code):
            continue
        first = ord(uppered[0])
        simple = code
        if len(uppered) == 1:
            simple = first
        else:
            titled = chr(code).title()
            if len(titled) == 1 and unicodedata.category(titled) == "Lt":
                simple = ord(titled)
        if simple != first:
            entries.append((code, [simple]))
    return entries


def compatibility_entries():
    entries = []
    for code in range(0x110000):
        if 0xD800 <= code <= 0xDFFF:
            continue
        mapping = unicodedata.decomposition(chr(code))
        if not mapping.startswith("<"):
            continue
        parts = mapping.split()[1:]
        entries.append((code, [int(part, 16) for part in parts]))
    return entries


def main():
    if len(sys.argv) != 2:
        sys.exit("usage: unicodegen.py OUTPUT")
    casefold, casefold_count = table(casefold_entries())
    compatibility, compatibility_count = table(compatibility_entries())
    lowercase, lowercase_count = table(lowercase_entries())
    uppercase, uppercase_count = table(uppercase_entries())
    simple_upper, simple_upper_count = table(simple_uppercase_entries())
    lines = [
        "package sit.gio",
        "",
        f"/// The Unicode version of the tables below.",
        f"fn unicodeDataVersion() String {{ \"{unicodedata.unidata_version}\" }}",
        "",
        "/// The code points with a full case folding.",
        f"fn unicodeCasefoldCount() u64 {{ {casefold_count} }}",
        "",
    ] + encoded_function("unicodeCasefoldBase64", ["Full case foldings: code point, length, folded code points; little-endian 32-bit words,", "ordered by code point, base64 encoded."], casefold) + [
        "",
        "/// The code points with a compatibility decomposition.",
        f"fn unicodeCompatibilityCount() u64 {{ {compatibility_count} }}",
        "",
    ] + encoded_function("unicodeCompatibilityBase64", ["One level of compatibility decomposition: code point, length, code points; little-endian", "32-bit words, ordered by code point, base64 encoded."], compatibility) + [
        "",
        "/// The code points with a full lowercase mapping.",
        f"fn unicodeLowercaseCount() u64 {{ {lowercase_count} }}",
        "",
    ] + encoded_function("unicodeLowercaseBase64", ["Full lowercase mappings: code point, length, lowered code points; little-endian 32-bit words,", "ordered by code point, base64 encoded."], lowercase) + [
        "",
        "/// The code points with a full uppercase mapping.",
        f"fn unicodeUppercaseCount() u64 {{ {uppercase_count} }}",
        "",
    ] + encoded_function("unicodeUppercaseBase64", ["Full uppercase mappings: code point, length, uppercased code points; little-endian 32-bit words,", "ordered by code point, base64 encoded."], uppercase) + [
        "",
        "/// The code points whose single-character uppercase differs from the first code point of the full mapping.",
        f"fn unicodeSimpleUpperCount() u64 {{ {simple_upper_count} }}",
        "",
    ] + encoded_function("unicodeSimpleUpperBase64", ["Single uppercase overrides: code point, length one, uppercased code point; little-endian 32-bit words,", "ordered by code point, base64 encoded."], simple_upper)
    open(sys.argv[1], "w").write("\n".join(lines) + "\n")


main()
