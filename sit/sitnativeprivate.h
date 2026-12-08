#pragma once

#include "sitnative.h"

G_BEGIN_DECLS

/**
 * SitNativeIface:
 *
 * The list of functions that must be implemented for the `SitNative` interface.
 */
struct _SitNativeInterface
{
  /*< private >*/
  GTypeInterface g_iface;

  /*< public >*/
  SitSurface *  (* get_surface)           (SitNative    *self);
  SitRenderer * (* get_renderer)          (SitNative    *self);

  void          (* get_surface_transform) (SitNative    *self,
                                           double       *x,
                                           double       *y);

  void          (* layout)                (SitNative    *self,
                                           int           width,
                                           int           height);
};

void    sit_native_queue_relayout         (SitNative    *native);

G_END_DECLS

