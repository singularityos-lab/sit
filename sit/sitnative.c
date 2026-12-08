/*
 * Copyright © 2019 Red Hat, Inc.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Authors: Matthias Clasen <mclasen@redhat.com>
 */

#include "config.h"

#include <math.h>


#include "sitcssboxesimplprivate.h"
#include "sitcsscolorvalueprivate.h"
#include "sitcsscornervalueprivate.h"
#include "sitcssnodeprivate.h"
#include "sitcssshadowvalueprivate.h"
#include "sitnativeprivate.h"
#include "sitwidgetprivate.h"

#include "sit/display/sitsurfaceprivate.h"

typedef struct _SitNativePrivate
{
  gulong update_handler_id;
  gulong layout_handler_id;
  gulong scale_changed_handler_id;
  gulong enter_monitor_handler_id;
  gulong leave_monitor_handler_id;
} SitNativePrivate;

static GQuark quark_sit_native_private;

/**
 * SitNative:
 *
 * An interface for widgets that have their own [class@Sit.Surface].
 *
 * The obvious example of a `SitNative` is `SitWindow`.
 *
 * Every widget that is not itself a `SitNative` is contained in one,
 * and you can get it with [method@Sit.Widget.get_native].
 *
 * To get the surface of a `SitNative`, use [method@Sit.Native.get_surface].
 * It is also possible to find the `SitNative` to which a surface
 * belongs, with [func@Sit.Native.get_for_surface].
 *
 * In addition to a [class@Sit.Surface], a `SitNative` also provides
 * a [class@Sit.Renderer] for rendering on that surface. To get the
 * renderer, use [method@Sit.Native.get_renderer].
 */

G_DEFINE_INTERFACE (SitNative, sit_native, SIT_TYPE_WIDGET)

static SitRenderer *
sit_native_default_get_renderer (SitNative *self)
{
  return NULL;
}

static void
sit_native_default_get_surface_transform (SitNative *self,
                                          double    *x,
                                          double    *y)
{
  *x = 0;
  *y = 0;
}

static void
sit_native_default_layout (SitNative *self,
                           int        width,
                           int        height)
{
}

static void
sit_native_default_init (SitNativeInterface *iface)
{
  iface->get_renderer = sit_native_default_get_renderer;
  iface->get_surface_transform = sit_native_default_get_surface_transform;
  iface->layout = sit_native_default_layout;

  quark_sit_native_private = g_quark_from_static_string ("sit-native-private");
}

static void
frame_clock_update_cb (SitFrameClock *clock,
                       SitNative     *native)
{
  if (SIT_IS_ROOT (native))
    sit_css_node_validate (sit_widget_get_css_node (SIT_WIDGET (native)));
}

static void
sit_native_layout (SitNative *self,
                   int        width,
                   int        height)
{
  SIT_NATIVE_GET_IFACE (self)->layout (self, width, height);
}

static void
surface_layout_cb (SitSurface *surface,
                   int         width,
                   int         height,
                   SitNative  *native)
{
  sit_native_layout (native, width, height);

  if (sit_widget_needs_allocate (SIT_WIDGET (native)))
    sit_native_queue_relayout (native);
}

static void
scale_changed_cb (SitSurface *surface,
                  GParamSpec *pspec,
                  SitNative  *native)
{
  _sit_widget_scale_changed (SIT_WIDGET (native));
}

static void
monitor_changed_cb (SitSurface *surface,
                    SitMonitor *monitor,
                    SitNative  *native)
{
  sit_widget_monitor_changed (SIT_WIDGET (native));
}

static void
verify_priv_unrealized (gpointer user_data)
{
  SitNativePrivate *priv = user_data;

  g_warn_if_fail (priv->update_handler_id == 0);
  g_warn_if_fail (priv->layout_handler_id == 0);
  g_warn_if_fail (priv->scale_changed_handler_id == 0);
  g_warn_if_fail (priv->enter_monitor_handler_id == 0);
  g_warn_if_fail (priv->leave_monitor_handler_id == 0);

  g_free (priv);
}

/**
 * sit_native_realize:
 * @self: a `SitNative`
 *
 * Realizes a `SitNative`.
 *
 * This should only be used by subclasses.
 */
void
sit_native_realize (SitNative *self)
{
  SitSurface *surface;
  SitFrameClock *clock;
  SitNativePrivate *priv;

  g_return_if_fail (g_object_get_qdata (G_OBJECT (self),
                                        quark_sit_native_private) == NULL);

  surface = sit_native_get_surface (self);
  clock = sit_surface_get_frame_clock (surface);
  g_return_if_fail (clock != NULL);

  priv = g_new0 (SitNativePrivate, 1);
  priv->update_handler_id = g_signal_connect_after (clock, "update",
                                              G_CALLBACK (frame_clock_update_cb),
                                              self);
  priv->layout_handler_id = g_signal_connect (surface, "layout",
                                              G_CALLBACK (surface_layout_cb),
                                              self);

  priv->scale_changed_handler_id = g_signal_connect (surface, "notify::scale-factor",
                                                     G_CALLBACK (scale_changed_cb),
                                                     self);

  priv->enter_monitor_handler_id = g_signal_connect (surface, "enter-monitor",
                                                     G_CALLBACK (monitor_changed_cb),
                                                     self);
  priv->leave_monitor_handler_id = g_signal_connect (surface, "leave-monitor",
                                                     G_CALLBACK (monitor_changed_cb),
                                                     self);

  g_object_set_qdata_full (G_OBJECT (self),
                           quark_sit_native_private,
                           priv,
                           verify_priv_unrealized);
}

/**
 * sit_native_unrealize:
 * @self: a `SitNative`
 *
 * Unrealizes a `SitNative`.
 *
 * This should only be used by subclasses.
 */
void
sit_native_unrealize (SitNative *self)
{
  SitNativePrivate *priv;
  SitSurface *surface;
  SitFrameClock *clock;

  priv = g_object_get_qdata (G_OBJECT (self), quark_sit_native_private);
  g_return_if_fail (priv != NULL);

  surface = sit_native_get_surface (self);
  clock = sit_surface_get_frame_clock (surface);
  g_return_if_fail (clock != NULL);

  g_clear_signal_handler (&priv->update_handler_id, clock);
  g_clear_signal_handler (&priv->layout_handler_id, surface);
  g_clear_signal_handler (&priv->scale_changed_handler_id, surface);
  g_clear_signal_handler (&priv->enter_monitor_handler_id, surface);
  g_clear_signal_handler (&priv->leave_monitor_handler_id, surface);

  g_object_set_qdata (G_OBJECT (self), quark_sit_native_private, NULL);
}

/**
 * sit_native_get_surface:
 * @self: a `SitNative`
 *
 * Returns the surface of this `SitNative`.
 *
 * Returns: (transfer none) (nullable): the surface of @self
 */
SitSurface *
sit_native_get_surface (SitNative *self)
{
  g_return_val_if_fail (SIT_IS_NATIVE (self), NULL);

  return SIT_NATIVE_GET_IFACE (self)->get_surface (self);
}

/**
 * sit_native_get_renderer:
 * @self: a `SitNative`
 *
 * Returns the renderer that is used for this `SitNative`.
 *
 * Returns: (transfer none) (nullable): the renderer for @self
 */
SitRenderer *
sit_native_get_renderer (SitNative *self)
{
  g_return_val_if_fail (SIT_IS_NATIVE (self), NULL);

  return SIT_NATIVE_GET_IFACE (self)->get_renderer (self);
}

/**
 * sit_native_get_surface_transform:
 * @self: a `SitNative`
 * @x: (out): return location for the x coordinate
 * @y: (out): return location for the y coordinate
 *
 * Retrieves the surface transform of @self.
 *
 * This is the translation from @self's surface coordinates into
 * @self's widget coordinates.
 */
void
sit_native_get_surface_transform (SitNative *self,
                                  double    *x,
                                  double    *y)
{
  g_return_if_fail (SIT_IS_NATIVE (self));
  g_return_if_fail (x != NULL);
  g_return_if_fail (y != NULL);

  SIT_NATIVE_GET_IFACE (self)->get_surface_transform (self, x, y);
}

/**
 * sit_native_get_for_surface:
 * @surface: a `SitSurface`
 *
 * Finds the `SitNative` associated with the surface.
 *
 * Returns: (transfer none) (nullable): the `SitNative` that is associated with @surface
 */
SitNative *
sit_native_get_for_surface (SitSurface *surface)
{
  SitWidget *widget;

  widget = (SitWidget *)sit_surface_get_widget (surface);

  if (widget && SIT_IS_NATIVE (widget))
    return SIT_NATIVE (widget);

  return NULL;
}

void
sit_native_queue_relayout (SitNative *self)
{
  SitWidget *widget = SIT_WIDGET (self);
  SitSurface *surface;
  SitFrameClock *clock;

  surface = sit_widget_get_surface (widget);
  clock = sit_widget_get_frame_clock (widget);
  if (clock == NULL)
    return;

  sit_frame_clock_request_phase (clock, SIT_FRAME_CLOCK_PHASE_UPDATE);
  sit_surface_request_layout (surface);
}

