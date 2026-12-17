import base64
import codecs
import re
import struct
import sys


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


def numbers(source, name):
    match = re.search(r"\b" + name + r"\[\]\s*=\s*\{(.*?)\};", source, re.S)
    if match is None:
        raise SystemExit(f"missing table {name}")
    return [int(value) for value in re.findall(r"-?\d+", match.group(1))]


def text_table(source, name):
    match = re.search(r"\b" + name + r"\[\]\s*=\s*\"(.*?)\";", source, re.S)
    if match is None:
        raise SystemExit(f"missing table {name}")
    return codecs.decode(match.group(1), "unicode_escape").encode("latin-1")


def scalar(source, name):
    match = re.search(r"\b" + name + r"\s*=\s*(\d+)\s*;", source)
    if match is None:
        raise SystemExit(f"missing value {name}")
    return int(match.group(1))


def main():
    source = open(sys.argv[1], encoding="utf-8").read()
    src = numbers(source, "src_table")
    ascii_bytes = bytes(value & 0xFF for value in numbers(source, "ascii_table"))
    mappings = numbers(source, "mappings_table")
    ranges = numbers(source, "mapping_ranges")
    chains = numbers(source, "chains_table")
    starts = numbers(source, "chain_starts")
    names = text_table(source, "locale_names")
    index = numbers(source, "locale_index")
    default = scalar(source, "default_item_id")
    lines = ["package sit.gio", ""]
    lines.append("/// default_item_id of gtranslit-data.h.")
    lines.append(f"fn translitDefaultItem() u32 {{ {default} }}")
    lines.append("")
    tables = [
        ("translitSourceBase64", ["src_table of gtranslit-data.h: little-endian 32-bit code points, base64 encoded."],
         struct.pack(f"<{len(src)}I", *src)),
        ("translitAsciiBase64", ["ascii_table of gtranslit-data.h, base64 encoded."], ascii_bytes),
        ("translitMappingsBase64", ["mappings_table of gtranslit-data.h: src and ascii as little-endian 16-bit words,",
                                    "base64 encoded."], struct.pack(f"<{len(mappings)}H", *mappings)),
        ("translitRangesBase64", ["mapping_ranges of gtranslit-data.h: start and length as little-endian 16-bit words,",
                                  "base64 encoded."], struct.pack(f"<{len(ranges)}H", *ranges)),
        ("translitChainsBase64", ["chains_table of gtranslit-data.h, base64 encoded."], bytes(chains)),
        ("translitChainStartsBase64", ["chain_starts of gtranslit-data.h, base64 encoded."], bytes(starts)),
        ("translitLocaleNamesBase64", ["locale_names of gtranslit-data.h, NUL separated, base64 encoded."], names),
        ("translitLocaleIndexBase64", ["locale_index of gtranslit-data.h: name offset and item id bytes, base64",
                                       "encoded."], bytes(index)),
    ]
    for position, (name, doc, data) in enumerate(tables):
        if position > 0:
            lines.append("")
        lines.extend(encoded_function(name, doc, data))
    with open(sys.argv[2], "w", encoding="utf-8") as output:
        output.write("\n".join(lines) + "\n")


main()
