#pragma once

#include <sit/sit.h>

#define PATH_TYPE_VIEW (path_view_get_type ())

G_DECLARE_FINAL_TYPE (PathView, path_view, PATH, VIEW, SitWidget)

SitWidget * path_view_new (SitPath *path1,
                           SitPath *path2);
