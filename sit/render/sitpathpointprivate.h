#pragma once

#include "sitpathpoint.h"
#include "sitcontourprivate.h"

G_BEGIN_DECLS

#define SIT_PATH_POINT_INIT(c,i,tt) ((SitPathPoint){ .contour=(c), .idx=(i), .t=(tt) })

static inline gboolean
sit_path_point_valid (const SitPathPoint *point,
                      SitPath            *path)
{
  const SitContour *contour;
  gsize n_ops;

  if (point == NULL)
    return FALSE;

  if (path == NULL)
    return TRUE;

  if (point->contour >= sit_path_get_n_contours (path))
    return FALSE;

  contour = sit_path_get_contour (path, point->contour);
  n_ops = sit_contour_get_n_ops (contour);
  if ((n_ops > 1 && point->idx >= n_ops) ||
      (n_ops == 1 && point->idx > n_ops))
    return FALSE;

  if (point->t < 0 || point->t > 1)
    return FALSE;

  return TRUE;
}

G_END_DECLS

