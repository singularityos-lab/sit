#pragma once

#if !defined (__SITWAYLAND_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/display/wayland/sitwayland.h> can be included directly."
#endif

#include <sit/display.h>

G_BEGIN_DECLS

typedef enum
{
  SIT_BACKGROUND_EFFECT_DISABLED,
  SIT_BACKGROUND_EFFECT_GLASS,
  SIT_BACKGROUND_EFFECT_BLUR,
  SIT_BACKGROUND_EFFECT_LIQUID
} SitBackgroundEffect;

SIT_AVAILABLE_IN_ALL
gboolean sit_wayland_surface_set_background_effect (SitSurface          *surface,
                                                    SitBackgroundEffect  mode,
                                                    const SitRectangle  *region,
                                                    guint                strength);

SIT_AVAILABLE_IN_ALL
gboolean sit_wayland_surface_set_background_effect_region (SitSurface           *surface,
                                                           SitBackgroundEffect   mode,
                                                           const cairo_region_t *region,
                                                           guint                 strength);

SIT_AVAILABLE_IN_ALL
gboolean sit_wayland_surface_set_background_effect_corner_radius (SitSurface *surface,
                                                                  guint       radius);

G_END_DECLS
