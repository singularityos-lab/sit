#pragma once

#include "sitsubsurfaceprivate.h"

#include "sitwaylandcolor-private.h"
#include "sitdisplay-wayland.h"
#include "wayland-client-protocol.h"


typedef struct _SitWaylandSubsurface SitWaylandSubsurface;
typedef struct _SitWaylandSubsurfaceClass SitWaylandSubsurfaceClass;

#define SIT_TYPE_WAYLAND_SUBSURFACE              (sit_wayland_subsurface_get_type ())
#define SIT_WAYLAND_SUBSURFACE(object)           (G_TYPE_CHECK_INSTANCE_CAST ((object), SIT_TYPE_WAYLAND_SUBSURFACE, SitWaylandSubsurface))
#define SIT_WAYLAND_SUBSURFACE_CLASS(klass)      (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_WAYLAND_SUBSURFACE, SitWaylandSubsurfaceClass))
#define SIT_IS_WAYLAND_SUBSURFACE(object)        (G_TYPE_CHECK_INSTANCE_TYPE ((object), SIT_TYPE_WAYLAND_SUBSURFACE))
#define SIT_WAYLAND_SUBSURFACE_GET_CLASS(obj)    (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_WAYLAND_SUBSURFACE, SitWaylandSubsurfaceClass))

struct _SitWaylandSubsurface
{
  SitSubsurface parent_instance;

  struct wl_surface *surface;
  struct wl_subsurface *subsurface;
  struct wp_viewport *viewport;
  SitWaylandColorSurface *color;

  SitTexture *texture;
  uint32_t fourcc;
  gboolean premultiplied;
  cairo_rectangle_int_t dest;
  graphene_rect_t source;
  enum wl_output_transform transform;

  struct wl_region *opaque_region;

  struct wl_callback *frame_callback;

  struct wl_surface *bg_surface;
  struct wl_subsurface *bg_subsurface;
  struct wp_viewport *bg_viewport;
  cairo_rectangle_int_t bg_rect;
  gboolean bg_attached;

  struct zwp_idle_inhibitor_v1 *idle_inhibitor;
};

struct _SitWaylandSubsurfaceClass
{
  SitSubsurfaceClass parent_class;
};

GType sit_wayland_subsurface_get_type (void) G_GNUC_CONST;

void sit_wayland_subsurface_request_frame        (SitSubsurface *subsurface);
void sit_wayland_subsurface_clear_frame_callback (SitSubsurface *subsurface);

SitSubsurface * sit_wayland_surface_create_subsurface (SitSurface *surface);

gboolean sit_wayland_subsurface_inhibit_idle   (SitSubsurface *subsurface);
void     sit_wayland_subsurface_uninhibit_idle (SitSubsurface *subsurface);
