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

  - `sit`, `sit.display` and `sit.render`: bindings for the toolkit, the
    display layer and the render layer;
  - `sit.glib`, `sit.gobject`, `sit.gio`, `sit.pango` and `sit.cairo`:
    bindings for the libraries `libsit-1` builds on;
  - `sit.layout` and `sit.input`: layout and input code compiled into
    `libsit-1`.

The `foundation-sit` branch holds the next SIT: written in Foundation,
without GObject, rendered with Vulkan.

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
