#include <sit/sit.h>

#ifdef SIT_WINDOWING_BROADWAY
#include <sit/display/broadway/sitbroadway.h>
#endif


#ifdef SIT_WINDOWING_WAYLAND
#include <sit/display/wayland/sitwayland.h>
#endif

#ifndef __OBJC__
#endif


int main() { return 0; }
