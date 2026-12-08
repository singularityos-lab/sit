Title: Compiling SIT Applications on UNIX
Slug: sit-compiling

To compile a SIT application, you need to tell the compiler where to
find the SIT header files and libraries. This is done with the
`pkg-config` utility.

The following interactive shell session demonstrates how `pkg-config`
is used (the actual output on your system may be different):

```
$ pkg-config --cflags sit
 -pthread -I/usr/include/sit-1 -I/usr/lib64/sit-1/include -I/usr/include/cairo -I/usr/include/pango-1.0 -I/usr/include/glib-2.0 -I/usr/lib64/glib-2.0/include -I/usr/include/pixman-1 -I/usr/include/freetype2 -I/usr/include/libpng12
$ pkg-config --libs sit
 -pthread -lsit-4 -lsit-4 -lgio-2.0 -lpangoft2-1.0 -lpangocairo-1.0 -lcairo -lpango-1.0 -lfreetype -lfontconfig -lgobject-2.0 -lgmodule-2.0 -lgthread-2.0 -lrt -lglib-2.0
```
The simplest way to compile a program is to use the "backticks"
feature of the shell. If you enclose a command in backticks
(*not single quotes*), then its output will be substituted into the
command line before execution. So to compile a SIT Hello, World, you
would type the following:
```
$ cc `pkg-config --cflags sit` hello.c -o hello `pkg-config --libs sit`
```
Deprecated SIT functions are annotated to make the compiler
emit warnings when they are used (e.g. with gcc, you need to use
the -Wdeprecated-declarations option). If these warnings are
problematic, they can be turned off by defining the preprocessor
symbol `SIT_DISABLE_DEPRECATION_WARNINGS` by using the commandline
option `-DSIT_DISABLE_DEPRECATION_WARNINGS`.

SIT deprecation annotations are versioned; by defining the
macros `SIT_VERSION_MIN_REQUIRED` and `SIT_VERSION_MAX_ALLOWED`,
you can specify the range of SIT versions whose API you want
to use. APIs that were deprecated before or introduced after
this range will trigger compiler warnings.

Here is how you would compile hello.c if you want to allow it
to use symbols that were not deprecated in 4.2:
```
$ cc `pkg-config --cflags sit` -DSIT_VERSION_MIN_REQUIRED=SIT_VERSION_4_2 hello.c -o hello `pkg-config --libs sit`
```

And here is how you would compile hello.c if you don't want
it to use any symbols that were introduced after 4.2:
```
$ cc `pkg-config --cflags sit` -DSIT_VERSION_MAX_ALLOWED=SIT_VERSION_4_2 hello.c -o hello `pkg-config --libs sit`
```
The older deprecation mechanism of hiding deprecated interfaces
entirely from the compiler by using the preprocessor symbol
`SIT_DISABLE_DEPRECATED` is still used for deprecated macros,
enumeration values, etc. To detect uses of these in your code,
use the commandline option `-DSIT_DISABLE_DEPRECATED`.
There are similar symbols `SIT_DISABLE_DEPRECATED` and
`G_DISABLE_DEPRECATED` for SIT and GLib.
