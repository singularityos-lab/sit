#pragma once

#include "sitcolorstateprivate.h"
#include "sitwaylanddisplay.h"
#include <wayland-client.h>

typedef struct _SitWaylandColor SitWaylandColor;

SitWaylandColor * sit_wayland_color_new                         (SitWaylandDisplay      *display);

void              sit_wayland_color_set_color_manager           (SitWaylandColor        *color,
                                                                 struct wl_registry     *registry,
                                                                 uint32_t                id,
                                                                 uint32_t                version);

void              sit_wayland_color_free                        (SitWaylandColor        *color);

gboolean          sit_wayland_color_prepare                     (SitWaylandColor        *color);

struct wl_proxy * sit_wayland_color_get_color_manager           (SitWaylandColor        *color);

void              sit_wayland_color_set_color_representation    (SitWaylandColor        *color,
                                                                 struct wl_registry     *registry,
                                                                 uint32_t                id,
                                                                 uint32_t                version);
struct wl_proxy * sit_wayland_color_get_color_representation_manager
                                                                (SitWaylandColor        *color);

typedef struct _SitWaylandColorSurface SitWaylandColorSurface;

typedef void      (* SitColorStateChanged)                      (SitWaylandColorSurface *self,
                                                                 SitColorState          *cs,
                                                                 gpointer                data);

SitWaylandColorSurface *
                  sit_wayland_color_surface_new                 (SitWaylandColor        *color,
                                                                 struct wl_surface      *wl_surface,
                                                                 SitColorStateChanged    callback,
                                                                 gpointer                data);

void              sit_wayland_color_surface_free                (SitWaylandColorSurface *self);

gboolean          sit_wayland_color_surface_can_set_color_state (SitWaylandColorSurface  *self,
                                                                 SitColorState           *cs,
                                                                 uint32_t                 fourcc,
                                                                 gboolean                 premultiplied,
                                                                 GError                 **error);
void              sit_wayland_color_surface_set_color_state     (SitWaylandColorSurface *self,
                                                                 SitColorState          *cs,
                                                                 uint32_t                fourcc,
                                                                 gboolean                premultiplied);
void              sit_wayland_color_surface_unset_color_state   (SitWaylandColorSurface *self);
