import os
import sys
import xml.etree.ElementTree as ET

RESERVED = {
    "service", "own", "open", "action", "attribute", "task", "timeout", "new", "capture", "sizeOf",
    "replace", "match", "view", "edit", "package", "switch", "pipeline", "format", "fn", "struct",
    "enum", "const", "var", "if", "else", "while", "for", "return", "break", "continue", "true",
    "false", "self", "import", "extern", "export", "unsafe", "spawn", "select", "union", "type",
    "contract", "impl", "in", "as", "discard", "with", "drop", "move", "never", "void", "loop",
    "where", "panic", "defer", "test", "state", "on", "from", "to", "and", "or", "not",
}


def camel(name):
    return "".join(part[:1].upper() + part[1:] for part in name.split("_") if part)


def lower_camel(name):
    text = camel(name)
    return text[:1].lower() + text[1:]


def field(name):
    text = lower_camel(name)
    if text in RESERVED:
        return text + "Value"
    return text


class Arg:
    def __init__(self, node):
        self.name = node.get("name")
        self.type = node.get("type")
        self.interface = node.get("interface")
        self.nullable = node.get("allow-null") == "true"


class Message:
    def __init__(self, node, index):
        self.name = node.get("name")
        self.index = index
        self.since = int(node.get("since", "1"))
        self.destructor = node.get("type") == "destructor"
        self.args = [Arg(a) for a in node.findall("arg")]

    def signature(self):
        text = "" if self.since == 1 else str(self.since)
        for arg in self.args:
            if arg.nullable:
                text += "?"
            if arg.type == "new_id" and arg.interface is None:
                text += "su"
            text += {
                "int": "i", "uint": "u", "fixed": "f", "string": "s", "object": "o",
                "new_id": "n", "array": "a", "fd": "h",
            }[arg.type]
        return text

    def type_slots(self):
        slots = []
        for arg in self.args:
            if arg.type == "new_id" and arg.interface is None:
                slots += [None, None]
            if arg.type in ("object", "new_id"):
                slots.append(arg.interface)
                continue
            slots.append(None)
        return slots


class Interface:
    def __init__(self, node, protocol):
        self.name = node.get("name")
        self.version = int(node.get("version"))
        self.protocol = protocol
        self.requests = [Message(m, i) for i, m in enumerate(node.findall("request"))]
        self.events = [Message(m, i) for i, m in enumerate(node.findall("event"))]
        self.type = lower_camel(self.name)


def load(paths):
    protocols = []
    for path in paths:
        root = ET.parse(path).getroot()
        name = root.get("name")
        interfaces = [Interface(node, name) for node in root.findall("interface")]
        protocols.append((name, interfaces))
    return protocols


def symbol(text):
    return "sit_wlp_" + text


def emit_tables(out, protocol, interfaces, ids):
    slots = []
    offsets = {}
    for iface in interfaces:
        for kind, messages in (("r", iface.requests), ("e", iface.events)):
            for message in messages:
                offsets[(iface.name, kind, message.index)] = len(slots)
                slots += message.type_slots()
    proto = lower_camel(protocol)
    if slots:
        out.append(f"export c var {proto}Types [{len(slots)}]*const WaylandInterface as {symbol(protocol + '_types')} = [")
        out.append("    " + ", ".join("null<*const WaylandInterface>()" for _ in slots))
        out.append("]")
        out.append("")
    for iface in interfaces:
        for kind, label, messages in (("r", "Requests", iface.requests), ("e", "Events", iface.events)):
            if not messages:
                continue
            out.append(f"export c var {iface.type}{label} [{len(messages)}]WaylandMessage as {symbol(iface.name + '_' + label.lower())} = [")
            entries = [f"    WaylandMessage {{ Name = cString(\"{message.name}\") Signature = cString(\"{message.signature()}\") }}" for message in messages]
            out.append(",\n".join(entries))
            out.append("]")
            out.append("")
        out.append(f"export c var {iface.type}Interface WaylandInterface as {symbol(iface.name + '_interface')} = WaylandInterface {{")
        out.append(f"    Name = cString(\"{iface.name}\")")
        out.append(f"    Version = {iface.version}")
        out.append(f"    MethodCount = {len(iface.requests)}")
        out.append(f"    EventCount = {len(iface.events)}")
        out.append("}")
        out.append("")
    out.append(f"fn init{camel(protocol)}Tables() void {{")
    out.append("    // SAFETY: runs once on the UI thread before any proxy of this protocol exists.")
    out.append("    unsafe {")
    for iface in interfaces:
        if iface.requests:
            out.append(f"        {iface.type}Interface.Methods = addressOf({iface.type}Requests[0])")
        if iface.events:
            out.append(f"        {iface.type}Interface.Events = addressOf({iface.type}Events[0])")
    index = 0
    for iface in interfaces:
        for kind, messages in (("r", iface.requests), ("e", iface.events)):
            for message in messages:
                for slot in message.type_slots():
                    if slot is not None:
                        out.append(f"        {proto}Types[{index}] = addressOf({lower_camel(slot)}Interface)")
                    index += 1
    for iface in interfaces:
        for kind, label, messages in (("r", "Requests", iface.requests), ("e", "Events", iface.events)):
            for message in messages:
                if message.args:
                    out.append(f"        {iface.type}{label}[{message.index}].Types = addressOf({proto}Types[{offsets[(iface.name, kind, message.index)]}])")
    out.append("    }")
    out.append("}")
    out.append("")


def param_type(arg, known):
    if arg.type == "int" or arg.type == "fd":
        return "i32"
    if arg.type == "uint":
        return "u32"
    if arg.type == "fixed":
        return "f64"
    if arg.type == "string":
        return "Option<String>" if arg.nullable else "String"
    if arg.type == "object":
        if arg.interface is None:
            return "wlObject"
        base = lower_camel(arg.interface)
        return f"Option<{base}>" if arg.nullable else base
    if arg.type == "array":
        return "&arena<u32>"
    raise ValueError(arg.type)


def emit_request(out, iface, message):
    creates = [a for a in message.args if a.type == "new_id"]
    params = []
    for arg in message.args:
        if arg.type == "new_id":
            if arg.interface is None:
                params.append("bindInterface u32")
                params.append("bindVersion u32")
            continue
        if arg.type == "array":
            params.append(f"&{field(arg.name)} arena<u32>")
            continue
        params.append(f"{field(arg.name)} {param_type(arg, None)}")
    result = "void"
    if creates:
        result = "wlObject" if creates[0].interface is None else lower_camel(creates[0].interface)
    name = camel(message.name)
    signature = ", ".join(["self"] + params)
    out.append(f"    fn {name}({signature}) {result} {{")
    count = sum(3 if (a.type == "new_id" and a.interface is None) else 1 for a in message.args)
    if count > 16:
        raise ValueError(f"{iface.name}.{message.name}: too many arguments")
    out.append("        var arguments = wlArguments()")
    index = 0
    for arg in message.args:
        name_ = field(arg.name)
        if arg.type == "new_id":
            if arg.interface is None:
                out.append("        const bindName = wlCString(wlInterfaceName(bindInterface))")
                out.append(f"        wlSetText(&arguments, {index}, bindName)")
                out.append(f"        wlSetUint(&arguments, {index + 1}, bindVersion)")
                index += 2
            out.append(f"        wlSetObject(&arguments, {index}, 0)")
            index += 1
            continue
        if arg.type in ("int", "fd"):
            out.append(f"        wlSetInt(&arguments, {index}, {name_})")
        if arg.type == "uint":
            out.append(f"        wlSetUint(&arguments, {index}, {name_})")
        if arg.type == "fixed":
            out.append(f"        wlSetInt(&arguments, {index}, wlFixedFrom({name_}))")
        if arg.type == "string":
            local = name_ + "Text"
            if arg.nullable:
                out.append(f"        const {local} = wlOptionalCString({name_})")
            else:
                out.append(f"        const {local} = wlCString({name_})")
            out.append(f"        wlSetText(&arguments, {index}, {local})")
        if arg.type == "object":
            if arg.nullable:
                out.append(f"        var {name_}Raw u64 = 0")
                out.append(f"        match {name_} {{")
                out.append("            None: {}")
                out.append(f"            Some(found): {{")
                out.append(f"                {name_}Raw = found.raw")
                out.append("            }")
                out.append("        }")
                out.append(f"        wlSetObject(&arguments, {index}, {name_}Raw)")
            else:
                out.append(f"        wlSetObject(&arguments, {index}, {name_}.raw)")
        if arg.type == "array":
            out.append(f"        const {name_}Array = wlArrayOf(&{name_})")
            out.append(f"        wlSetArray(&arguments, {index}, {name_}Array)")
        index += 1
    flags = "1" if message.destructor else "0"
    if creates:
        target = "bindInterface" if creates[0].interface is None else f"{lower_camel(creates[0].interface)}Id()"
        version = "bindVersion" if creates[0].interface is None else "wlProxyVersionOf(self.raw)"
        out.append(f"        const created = wlMarshal(self.raw, {message.index}, {target}, {version}, {flags}, &arguments)")
        out.append(f"        wlAttach(created, {target})")
        if creates[0].interface is None:
            out.append("        wlObject { raw = created }")
        else:
            out.append(f"        {lower_camel(creates[0].interface)} {{ raw = created }}")
    else:
        out.append(f"        discard wlMarshal(self.raw, {message.index}, 0, wlProxyVersionOf(self.raw), {flags}, &arguments)")
    out.append("    }")
    out.append("")


def event_payload(arg):
    if arg.type in ("int", "fd"):
        return "i32"
    if arg.type == "uint":
        return "u32"
    if arg.type == "fixed":
        return "f64"
    if arg.type == "string":
        return "Option<String>" if arg.nullable else "String"
    if arg.type in ("object", "new_id"):
        return "u64"
    if arg.type == "array":
        return "own arena<u32>"
    raise ValueError(arg.type)


def emit_proxy(out, iface, ids):
    out.append(f"struct {iface.type} {{")
    out.append("    raw u64")
    out.append("")
    for message in iface.requests:
        emit_request(out, iface, message)
    if not any(m.destructor for m in iface.requests):
        out.append("    fn Release(self) void {")
        out.append("        wlProxyDestroyRaw(self.raw)")
        out.append("    }")
        out.append("")
    out.append("}")
    out.append("")
    out.append(f"fn {iface.type}Id() u32 {{")
    out.append(f"    {ids[iface.name]}")
    out.append("}")
    out.append("")


def emit_events(out, iface):
    for message in iface.events:
        out.append(f"struct {iface.type}{camel(message.name)}Event {{")
        out.append("    proxy u64")
        for arg in message.args:
            out.append(f"    {field(arg.name)} {event_payload(arg)}")
        out.append("}")
        out.append("")


def emit_decoder(out, iface):
    if not iface.events:
        return
    out.append(f"fn decode{camel(iface.name)}(proxy u64, opcode u32, arguments u64) Option<wlEvent> {{")
    for message in iface.events:
        out.append(f"    if opcode == {message.index} {{")
        for index, arg in enumerate(message.args):
            local = field(arg.name)
            source = f"arguments, {index}"
            if arg.type in ("int", "fd"):
                out.append(f"        const {local} = wlArgumentInt({source})")
            if arg.type == "uint":
                out.append(f"        const {local} = wlArgumentUint({source})")
            if arg.type == "fixed":
                out.append(f"        const {local} = wlFixedTo(wlArgumentInt({source}))")
            if arg.type == "string":
                if arg.nullable:
                    out.append(f"        const {local} = wlArgumentOptionalString({source})")
                else:
                    out.append(f"        const {local} = wlArgumentString({source})")
            if arg.type == "object":
                out.append(f"        const {local} = wlArgumentObject({source})")
            if arg.type == "new_id":
                out.append(f"        const {local} = wlArgumentObject({source})")
                out.append(f"        wlAttach({local}, {lower_camel(arg.interface)}Id())")
            if arg.type == "array":
                out.append(f"        var {local} = wlArgumentArray({source})")
        fields = ["proxy = proxy"] + [
            f"{field(a.name)} = ${field(a.name)}" if a.type == "array" else f"{field(a.name)} = {field(a.name)}"
            for a in message.args
        ]
        variant = camel(iface.name) + camel(message.name)
        out.append(f"        return .Some(wlEvent.{variant}({iface.type}{camel(message.name)}Event {{")
        for f in fields:
            out.append(f"            {f}")
        out.append("        }))")
        out.append("    }")
    out.append("    .None")
    out.append("}")
    out.append("")


def main():
    output = sys.argv[1]
    paths = sys.argv[2:]
    protocols = load(paths)
    ids = {}
    all_interfaces = []
    for _, interfaces in protocols:
        for iface in interfaces:
            ids[iface.name] = len(ids) + 1
            all_interfaces.append(iface)
    known = set(ids)
    for iface in all_interfaces:
        for message in iface.requests + iface.events:
            for arg in message.args:
                if arg.interface and arg.interface not in known:
                    sys.exit(f"{iface.name}.{message.name}: unknown interface {arg.interface}")
    header = "package sit\n\n"
    for name, interfaces in protocols:
        out = []
        emit_tables(out, name, interfaces, ids)
        for iface in interfaces:
            emit_proxy(out, iface, ids)
            emit_events(out, iface)
            emit_decoder(out, iface)
        with open(os.path.join(output, f"wlp_{name.replace('-', '_')}.fn"), "w") as handle:
            handle.write(header + "\n".join(out).rstrip() + "\n")
    out = []
    out.append("enum wlEvent {")
    for iface in all_interfaces:
        for message in iface.events:
            out.append(f"    {camel(iface.name)}{camel(message.name)}({iface.type}{camel(message.name)}Event)")
    out.append("}")
    out.append("")
    out.append("fn initWlTables() void {")
    out.append("    initWlInterfaceTable()")
    for name, _ in protocols:
        out.append(f"    init{camel(name)}Tables()")
    out.append("}")
    out.append("")
    out.append("fn wlInterfaceCount() u32 {")
    out.append(f"    {len(all_interfaces)}")
    out.append("}")
    out.append("")
    out.append(f"export c var wlInterfaceTable [{len(all_interfaces) + 1}]*const WaylandInterface as {symbol('interface_table')} = [")
    out.append("    " + ", ".join("null<*const WaylandInterface>()" for _ in range(len(all_interfaces) + 1)))
    out.append("]")
    out.append("")
    out.append("fn initWlInterfaceTable() void {")
    out.append("    // SAFETY: runs once on the UI thread before any proxy exists.")
    out.append("    unsafe {")
    for iface in all_interfaces:
        out.append(f"        wlInterfaceTable[{ids[iface.name]}] = addressOf({iface.type}Interface)")
    out.append("    }")
    out.append("}")
    out.append("")
    out.append("fn wlDecode(id u32, proxy u64, opcode u32, arguments u64) Option<wlEvent> {")
    for iface in all_interfaces:
        if iface.events:
            out.append(f"    if id == {ids[iface.name]} return decode{camel(iface.name)}(proxy, opcode, arguments)")
    out.append("    .None")
    out.append("}")
    with open(os.path.join(output, "wlp_index.fn"), "w") as handle:
        handle.write(header + "\n".join(out).rstrip() + "\n")


main()
