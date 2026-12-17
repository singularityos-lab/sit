import re
import sys

source = open(sys.argv[1]).read()
blocks = re.findall(r"typedef enum \{(.*?)\} (Atspi\w+);", source, re.S)
wanted = {
    "AtspiRole": ("AtspiRole", "ATSPI_ROLE_"),
    "AtspiStateType": ("AtspiState", "ATSPI_STATE_"),
    "AtspiRelationType": ("AtspiRelation", "ATSPI_RELATION_"),
    "AtspiTextBoundaryType": ("AtspiTextBoundary", "ATSPI_TEXT_BOUNDARY_"),
    "AtspiTextGranularity": ("AtspiTextGranularity", "ATSPI_TEXT_GRANULARITY_"),
    "AtspiCoordType": ("AtspiCoordType", "ATSPI_COORD_TYPE_"),
    "AtspiComponentLayer": ("AtspiComponentLayer", "ATSPI_COMPONENT_LAYER_"),
    "AtspiScrollType": ("AtspiScrollType", "ATSPI_SCROLL_"),
    "AtspiLive": ("AtspiLive", "ATSPI_LIVE_"),
}


def camel(name):
    return "".join(part.capitalize() for part in name.lower().split("_"))


lines = ["package sit", ""]
for body, cname in blocks:
    if cname not in wanted:
        continue
    fname, prefix = wanted[cname]
    entries = []
    value = 0
    for item in body.split(","):
        item = re.sub(r"/\*.*?\*/", "", item, flags=re.S).strip()
        if not item:
            continue
        if "=" in item:
            key, number = [part.strip() for part in item.split("=")]
            value = int(number)
        else:
            key = item
        if key.endswith("LAST_DEFINED"):
            value += 1
            continue
        entries.append((camel(key[len(prefix):]), value))
        value += 1
    lines.append("/// " + cname + ".")
    lines.append("enum " + fname + " {")
    for name, _ in entries:
        lines.append("    " + name)
    lines.append("}")
    lines.append("")
    lines.append("fn " + fname[0].lower() + fname[1:] + "Code(value " + fname + ") u32 {")
    lines.append("    match value {")
    for name, number in entries:
        lines.append("        " + name + ": " + str(number))
    lines.append("    }")
    lines.append("}")
    lines.append("")
open(sys.argv[2], "w").write("\n".join(lines))
