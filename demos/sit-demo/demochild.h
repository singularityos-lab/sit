#pragma once

#include <sit/sit.h>

#define DEMO_TYPE_CHILD (demo_child_get_type ())
G_DECLARE_FINAL_TYPE (DemoChild, demo_child, DEMO, CHILD, SitWidget)

SitWidget * demo_child_new (const char *color);
