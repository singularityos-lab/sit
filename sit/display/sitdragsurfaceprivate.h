#pragma once

#include "sitdragsurface.h"
#include "sitdragsurfacesize.h"

G_BEGIN_DECLS


struct _SitDragSurfaceInterface
{
  GTypeInterface g_iface;

  gboolean (* present) (SitDragSurface *drag_surface,
                        int             width,
                        int             height);
};

void sit_drag_surface_notify_compute_size (SitDragSurface     *surface,
                                           SitDragSurfaceSize *size);

G_END_DECLS

