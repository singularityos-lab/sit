#pragma once

#include <sit/display/sitframeclock.h>
#include <sit/display/wayland/sitdisplay-wayland.h>
#include <sit/display/wayland/sitwaylanddisplay.h>

G_BEGIN_DECLS

typedef struct _SitWaylandPresentationTime SitWaylandPresentationTime;

SitWaylandPresentationTime *sit_wayland_presentation_time_new   (SitWaylandDisplay          *display);
void                        sit_wayland_presentation_time_track (SitWaylandPresentationTime *self,
                                                                 SitFrameClock              *frame_clock,
                                                                 struct wl_surface          *surface,
                                                                 gint64                      frame_number);
void                        sit_wayland_presentation_time_free  (SitWaylandPresentationTime *self);

G_END_DECLS
