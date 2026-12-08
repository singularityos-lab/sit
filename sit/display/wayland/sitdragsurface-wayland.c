/*
 * Copyright © 2022 Red Hat, Inc.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public License
 * as published by the Free Software Foundation; either version 2 of
 * the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#include "config.h"

#include "sitdragsurface-wayland.h"

#include "sitsurface-wayland-private.h"

#include "sitdeviceprivate.h"
#include "sitdisplay-wayland.h"
#include "sitdragsurfaceprivate.h"
#include "siteventsprivate.h"
#include "sitframeclockidleprivate.h"
#include "sitglcontext-wayland.h"
#include "sitmonitor-wayland.h"
#include "sitpopupprivate.h"
#include "sitseat-wayland.h"
#include "sitsurfaceprivate.h"
#include "sittoplevelprivate.h"
#include "sitdevice-wayland-private.h"
#include "sitdragsurfacesizeprivate.h"

#include <wayland/xdg-shell-unstable-v6-client-protocol.h>
#include <wayland/xdg-foreign-unstable-v2-client-protocol.h>

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>

#include <netinet/in.h>
#include <unistd.h>

#include "sitsurface-wayland-private.h"

typedef struct
{
  SitWaylandSurface parent_instance;
} SitWaylandDragSurface;

typedef struct
{
  SitWaylandSurfaceClass parent_class;
} SitWaylandDragSurfaceClass;

static void sit_wayland_drag_surface_iface_init (SitDragSurfaceInterface *iface);

#define SIT_IS_WAYLAND_DRAG_SURFACE(object) (G_TYPE_CHECK_INSTANCE_TYPE ((object), SIT_TYPE_WAYLAND_DRAG_SURFACE))

G_DEFINE_TYPE_WITH_CODE (SitWaylandDragSurface, sit_wayland_drag_surface, SIT_TYPE_WAYLAND_SURFACE,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_DRAG_SURFACE,
                                                sit_wayland_drag_surface_iface_init))


static void
sit_wayland_drag_surface_init (SitWaylandDragSurface *surface)
{
}

static gboolean
sit_wayland_drag_surface_compute_size (SitSurface *surface)
{
  SitWaylandSurface *impl = SIT_WAYLAND_SURFACE (surface);

  if (impl->next_layout.surface_geometry_dirty)
    {
      SitDragSurfaceSize size;

      sit_drag_surface_size_init (&size);
      size.width = impl->next_layout.configured_width;
      size.height = impl->next_layout.configured_height;

      sit_drag_surface_notify_compute_size (SIT_DRAG_SURFACE (surface), &size);

      impl->next_layout.configured_width = size.width;
      impl->next_layout.configured_height = size.height;

      sit_wayland_surface_update_size (surface,
                                       impl->next_layout.configured_width,
                                       impl->next_layout.configured_height,
                                       &impl->scale);

      impl->next_layout.surface_geometry_dirty = FALSE;
    }

  return FALSE;
}

static void
sit_wayland_drag_surface_constructed (GObject *object)
{
  SitSurface *surface = SIT_SURFACE (object);
  SitFrameClock *frame_clock;

  frame_clock = _sit_frame_clock_idle_new ();
  sit_surface_set_frame_clock (surface, frame_clock);
  g_object_unref (frame_clock);

  G_OBJECT_CLASS (sit_wayland_drag_surface_parent_class)->constructed (object);
}

static void
sit_wayland_drag_surface_class_init (SitWaylandDragSurfaceClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);
  SitSurfaceClass *surface_class = SIT_SURFACE_CLASS (class);

  object_class->constructed = sit_wayland_drag_surface_constructed;

  surface_class->compute_size = sit_wayland_drag_surface_compute_size;
}

static void
maybe_notify_mapped (SitSurface *surface)
{
  if (surface->destroyed)
    return;

  if (!SIT_SURFACE_IS_MAPPED (surface))
    sit_surface_set_is_mapped (surface, TRUE);
}

static gboolean
sit_wayland_drag_surface_present (SitDragSurface *drag_surface,
                                  int             width,
                                  int             height)
{
  SitSurface *surface = SIT_SURFACE (drag_surface);
  SitWaylandSurface *impl = SIT_WAYLAND_SURFACE (surface);

  impl->mapped = TRUE;

  impl->next_layout.configured_width = width;
  impl->next_layout.configured_height = height;
  impl->next_layout.surface_geometry_dirty = TRUE;
  sit_surface_request_layout (surface);

  maybe_notify_mapped (surface);

  return TRUE;
}

static void
sit_wayland_drag_surface_iface_init (SitDragSurfaceInterface *iface)
{
  iface->present = sit_wayland_drag_surface_present;
}

