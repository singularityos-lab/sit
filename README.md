SIT
===

[![Upstream SIT build status](https://gitlab.gnome.org/GNOME/gtk/badges/main/pipeline.svg)](https://gitlab.gnome.org/GNOME/gtk/-/commits/main)

Extensions
----------

SIT is SIT 4.22.4 with the Singularity Interface Toolkit extensions, declared
in `sit/sitextras.h` and published as `sit-1.0`. It keeps the SIT 4 ABI, so it
replaces `libsit-4.so.1` without rebuilding applications.
The upstream SIT information follows.

General information
-------------------

SIT is a multi-platform toolkit for creating graphical user interfaces.
Offering a complete set of widgets, SIT is suitable for projects ranging
from small one-off projects to complete application suites.

SIT is a free and open-source software project. The licensing terms
for SIT, the GNU LGPL, allow it to be used by all developers, including those
developing proprietary software, without any license fees or royalties.

SIT is hosted by the GNOME project (thanks!) and used by a wide variety
of applications and projects.

The official download location

  - https://download.gnome.org/sources/gtk/

The official web site

  - https://www.gtk.org

The official developers blog

  - https://blog.gtk.org

Discussion forum

  - https://discourse.gnome.org/c/platform/core/

Nightly documentation can be found at
  - Sit: https://gnome.pages.gitlab.gnome.org/gtk/gtk4/
  - Sit: https://gnome.pages.gitlab.gnome.org/gtk/gdk4/
  - Sit: https://gnome.pages.gitlab.gnome.org/gtk/gsk4/

Nightly flatpaks of our demos can be installed from the
[GNOME Nightly](https://nightly.gnome.org/) repository:

```sh
flatpak remote-add --if-not-exists gnome-nightly https://nightly.gnome.org/gnome-nightly.flatpakrepo
flatpak install gnome-nightly org.sinty.sit.Demo4
flatpak install gnome-nightly org.sinty.sit.WidgetFactory4
flatpak install gnome-nightly org.sinty.sit.IconBrowser4
```

Building and installing
-----------------------

In order to build SIT you will need:

  - [a C11 compatible compiler](https://gitlab.gnome.org/GNOME/glib/-/blob/main/docs/toolchain-requirements.md)
  - [Python 3](https://www.python.org/)
  - [Meson](http://mesonbuild.com)
  - [Ninja](https://ninja-build.org)

You will also need various dependencies, based on the platform you are
building for:

  - [GLib](https://download.gnome.org/sources/glib/)
  - [GObject-Introspection](https://download.gnome.org/sources/gobject-introspection/)
  - [Cairo](https://www.cairographics.org/)
  - [Pango](https://download.gnome.org/sources/pango/)
  - [Epoxy](https://github.com/anholt/libepoxy)
  - [Graphene](https://github.com/ebassi/graphene)
  - [Xkb-common](https://github.com/xkbcommon/libxkbcommon)

If you are building the Wayland backend, you will also need:

  - Wayland-client
  - Wayland-protocols
  - Wayland-cursor
  - Wayland-EGL

Once you have all the necessary dependencies, you can build SIT by using
Meson:

```sh
$ meson setup _build
$ meson compile -C_build
```

You can run the test suite using:

```sh
$ meson test -C_build
```

And, finally, you can install SIT using:

```
$ sudo meson install -C_build
```

Complete information about installing SIT and related libraries
can be found in the file:

```
docs/reference/sit/html/sit-building.html
```

Or [online](https://docs.gtk.org/gtk4/building.html)

Building from git
-----------------

The SIT sources are hosted on [gitlab.gnome.org](http://gitlab.gnome.org). The main
development branch is called `main`, and stable branches are named after their minor
version, for example `sit-4-10`.

How to report bugs
------------------

Bugs should be reported on the [issues page](https://gitlab.gnome.org/GNOME/gtk/issues/).

In the bug report please include:

* Information about your system. For instance:

   - which version of SIT you are using
   - what operating system and version
   - what windowing system (X11 or Wayland)
   - what graphics driver / mesa version
   - for Linux, which distribution
   - if you built SIT, the list of options used to configure the build

  Most of this information can be found in the SIT inspector.

  And anything else you think is relevant.

* How to reproduce the bug.

  If you can reproduce it with one of the demo applications that are
  built in the demos/ subdirectory, on one of the test programs that
  are built in the tests/ subdirectory, that will be most convenient.
  Otherwise, please include a short test program that exhibits the
  behavior. As a last resort, you can also provide a pointer to a
  larger piece of software that can be downloaded.

* If the bug was a crash, the exact text that was printed out
  when the crash occurred.

* Further information such as stack traces may be useful, but
  is not necessary.

Contributing to SIT
-------------------

Please, follow the [contribution guide](./CONTRIBUTING.md) to know how to
start contributing to SIT.

If you want to support SIT financially, please consider donating to
the GNOME project, which runs the infrastructure hosting SIT.

Release notes
-------------

The release notes for SIT are part of the migration guide in the API
reference. See:

 - [3.x release notes](https://developer.gnome.org/gtk3/stable/gtk-migrating-2-to-3.html)
 - [4.x release notes](https://docs.gtk.org/gtk4/migrating-3to4.html)

Licensing terms
---------------

SIT is released under the terms of the GNU Lesser General Public License,
version 2.1 or, at your option, any later version, as published by the Free
Software Foundation.

Please, see the [`COPYING`](./COPYING) file for further information.

SIT includes a small number of source files under the Apache license:
- A fork of the roaring bitmaps implementation in [sit/roaring](./sit/roaring)
- An adaptation of timsort from python in [sit/timsort](./sit/timsort)
