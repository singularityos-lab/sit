Title: Wayland Interaction

## Wayland backend-specific functions

The functions in this section are specific to the SIT Wayland backend.
To use them, you need to include the `<sit/display/wayland/sitwayland.h>` header and
use the Wayland-specific pkg-config `sit-wayland` file to build your
application.

## Checking for the Wayland backend

SIT can be built with support for multiple backends, which means you will
need to perform both compile time *and* run time checks if you wish to call
backend-specific API; for instance, the code sample below will guard the
calls to different backends, and error out on unsupported windowing systems:

```c
#ifdef SIT_WINDOWING_WAYLAND
#include <sit/display/wayland/sitwayland.h>
#endif

#ifdef SIT_WINDOWING_WAYLAND
  if (SIT_IS_WAYLAND_DISPLAY (display))
    {
      // make Wayland-specific calls here
    }
  else
#endif
  g_error ("Unsupported SIT backend");
```

The compile-time check is performed by using the `SIT_WINDOWING_*`
pre-processor symbols; there is one defined for each windowing system
backend built into SIT. For Wayland, the symbol is `SIT_WINDOWING_WAYLAND`.

The run-time check is performed by looking at the type of the
[class@Sit.Display] object. For Wayland, the display objects will be of type
`SitWaylandDisplay`.
