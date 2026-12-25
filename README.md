SIT
===

SIT is the Singularity Interface Toolkit: the UI toolkit of Sinty and of the
Singularity desktop and its applications.

  - the library is `libsit-1` and the pkg-config module is `sit-1`;
  - C symbols use the `sit_` prefix and types the `Sit` prefix;
  - the introspection namespace is `Sit-1` and the Vala bindings are
    `sit-1.vapi`.

Parts of SIT are written in Foundation. The Foundation packages live in
`foundation/` and are published in the Foundation registry:

  - `sit` and `sit.gio` 1.0: the toolkit written in Foundation, without
    GObject and rendered with Vulkan, and its files, settings, D-Bus and main
    loop. Foundation applications use these;
  - `sit.layout` and `sit.input`: layout and input code compiled into
    `libsit-1` too;
  - `sit.peas`: plugin loading.

The earlier bindings over `libsit-1` (`sit` 0.1, `sit.display`, `sit.render`,
`sit.glib`, `sit.gobject`, `sit.pango` and `sit.cairo`) stay in the registry.

An application declares the packages it uses in `foundation.package`:

```text
dependency sit ^1.0.0 registry foundation
```

Building and installing
-----------------------

To build SIT you need a C11 compiler, Python 3, Meson and Ninja, and these
libraries:

  - GLib and GObject-Introspection
  - Cairo and Pango
  - Epoxy
  - Graphene
  - xkbcommon
  - Wayland client, protocols, cursor and EGL, for the Wayland backend

Build, test and install with Meson:

```sh
$ meson setup _build
$ meson compile -C _build
$ meson test -C _build
$ meson install -C _build
```

Licensing terms
---------------

SIT is released under the terms of the GNU Lesser General Public License,
version 2.1 or, at your option, any later version, as published by the Free
Software Foundation. See the [`COPYING`](./COPYING) file.

SIT includes a small number of source files under the Apache license:

  - a fork of the roaring bitmaps implementation in [sit/roaring](./sit/roaring)
  - an adaptation of timsort from Python in [sit/timsort](./sit/timsort)

Copyright holders are listed in [`AUTHORS`](./AUTHORS) and in the source
files.
