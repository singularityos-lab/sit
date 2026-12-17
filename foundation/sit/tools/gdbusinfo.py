import sys
import xml.etree.ElementTree as ElementTree


def quote(value):
    return '"' + value.replace("\\", "\\\\").replace('"', '\\"').replace("\n", "\\n") + '"'


def annotations_xml(node, indent):
    out = ""
    for annotation in node.findall("annotation"):
        out += "%s<annotation name=\"%s\" value=\"%s\"/>\n" % (" " * indent, annotation.get("name"), annotation.get("value"))
    return out


def arg_xml(arg, name, indent, extra):
    out = "%s<arg type=\"%s\" name=\"%s\"" % (" " * indent, arg.get("type"), name)
    if extra:
        out += " " + extra
    inner = annotations_xml(arg, indent + 2)
    if not inner:
        return out + "/>\n"
    return out + ">\n" + inner + "%s</arg>\n" % (" " * indent)


def arg_name(node, arg):
    return arg.get("name") or "unnamed_arg%d" % list(node.findall("arg")).index(arg)


def interface_xml(interface, indent):
    pad = " " * indent
    out = "%s<interface name=\"%s\">\n" % (pad, interface.get("name"))
    out += annotations_xml(interface, indent + 2)
    for method in interface.findall("method"):
        ins = [arg for arg in method.findall("arg") if arg.get("direction", "in") == "in"]
        outs = [arg for arg in method.findall("arg") if arg.get("direction") == "out"]
        head = "%s<method name=\"%s\"" % (" " * (indent + 2), method.get("name"))
        notes = annotations_xml(method, indent + 4)
        if not notes and not ins and not outs:
            out += head + "/>\n"
            continue
        out += head + ">\n" + notes
        for arg in ins:
            out += arg_xml(arg, arg_name(method, arg), indent + 4, "direction=\"in\"")
        for arg in outs:
            out += arg_xml(arg, arg_name(method, arg), indent + 4, "direction=\"out\"")
        out += "%s</method>\n" % (" " * (indent + 2))
    for signal in interface.findall("signal"):
        args = signal.findall("arg")
        head = "%s<signal name=\"%s\"" % (" " * (indent + 2), signal.get("name"))
        notes = annotations_xml(signal, indent + 4)
        if not notes and not args:
            out += head + "/>\n"
            continue
        out += head + ">\n" + notes
        for arg in args:
            out += arg_xml(arg, arg_name(signal, arg), indent + 4, None)
        out += "%s</signal>\n" % (" " * (indent + 2))
    for prop in interface.findall("property"):
        head = "%s<property type=\"%s\" name=\"%s\" access=\"%s\"" % (" " * (indent + 2), prop.get("type"), prop.get("name"), prop.get("access"))
        notes = annotations_xml(prop, indent + 4)
        if not notes:
            out += head + "/>\n"
            continue
        out += head + ">\n" + notes + "%s</property>\n" % (" " * (indent + 2))
    out += "%s</interface>\n" % pad
    return out


interfaces = []
for path in sys.argv[2:]:
    for interface in ElementTree.parse(path).getroot().iter("interface"):
        interfaces.append(interface)

lines = ["package sit", "", "import std.text", ""]
lines.append("/// The introspection of an AT-SPI interface, as g_dbus_interface_info_generate_xml writes it at indent 2.")
lines.append("fn atspiInterfaceXml(name String) String {")
for interface in interfaces:
    lines.append("    if name == %s return %s" % (quote(interface.get("name")), quote(interface_xml(interface, 2))))
lines.append("    \"\"")
lines.append("}")
lines.append("")
lines.append("/// The in and out signatures of a method of an AT-SPI interface.")
lines.append("fn atspiMethodSignature(interface String, method String) Option<busMethodSignature> {")
for interface in interfaces:
    for method in interface.findall("method"):
        ins = "".join(arg.get("type") for arg in method.findall("arg") if arg.get("direction", "in") == "in")
        outs = "".join(arg.get("type") for arg in method.findall("arg") if arg.get("direction") == "out")
        lines.append("    if interface == %s && method == %s return .Some(busMethodSignature { input = %s output = %s })" % (quote(interface.get("name")), quote(method.get("name")), quote("(" + ins + ")"), quote("(" + outs + ")")))
lines.append("    .None")
lines.append("}")
lines.append("")
lines.append("/// Whether the AT-SPI interface is known.")
lines.append("fn atspiInterfaceKnown(interface String) bool {")
lines.append("    text.ByteLen(atspiInterfaceXml(interface)) > 0")
lines.append("}")
lines.append("")
lines.append("/// The properties of an AT-SPI interface, in the order of its introspection data.")
lines.append("fn atspiProperties(interface String) own arena<busPropertySignature> {")
lines.append("    var properties = newArena<busPropertySignature>()")
for interface in interfaces:
    props = interface.findall("property")
    if not props:
        continue
    lines.append("    if interface == %s {" % quote(interface.get("name")))
    for prop in props:
        access = prop.get("access")
        lines.append("        discard properties.add(busPropertySignature { name = %s signature = %s readable = %s writable = %s })" % (quote(prop.get("name")), quote(prop.get("type")), "true" if "read" in access else "false", "true" if "write" in access else "false"))
    lines.append("    }")
lines.append("    properties")
lines.append("}")
open(sys.argv[1], "w").write("\n".join(lines) + "\n")
