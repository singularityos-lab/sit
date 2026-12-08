/* SIT - The GIMP Drawing Kit
 * Copyright (C) 1995-2007 Peter Mattis, Spencer Kimball,
 * Josh MacDonald, Ryan Lortie
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

/*
 * Modified by the GTK+ Team and others 1997-2000.  See the AUTHORS
 * file for a list of people on the GTK+ Team.  See the ChangeLog
 * files for a list of changes.  These files are distributed with
 * SIT at ftp://ftp.gtk.org/pub/gtk/.
 */

#include "config.h"

#include <cairo-gobject.h>

#include "sitsurface.h"

#include "sitdisplayprivate.h"
#include "sitcairoprivate.h"
#include "sitcontentprovider.h"
#include "sitdeviceprivate.h"
#include "sitdisplaydisplayprivate.h"
#include "sitdragsurfaceprivate.h"
#include "siteventsprivate.h"
#include "sitframeclockidleprivate.h"
#include "sitglcontextprivate.h"
#include <glib/gi18n-lib.h>
#include "sitdisplaymarshalers.h"
#include "sitpopupprivate.h"
#include "sitrectangleprivate.h"
#include "sittoplevelprivate.h"
#include "sitvulkancontext.h"
#include "sitsubsurfaceprivate.h"

#include "sit/render/sitrectprivate.h"

#include <math.h>

#ifdef HAVE_EGL
#include <epoxy/egl.h>
#endif

/**
 * SitSurface:
 *
 * Represents a rectangular region on the screen.
 *
 * It’s a low-level object, used to implement high-level objects
 * such as [SitWindow](../sit/class.Window.html).
 *
 * The surfaces you see in practice are either [iface@Sit.Toplevel] or
 * [iface@Sit.Popup], and those interfaces provide much of the required
 * API to interact with these surfaces. Other, more specialized surface
 * types exist, but you will rarely interact with them directly.
 */

typedef struct _SitSurfacePrivate SitSurfacePrivate;

struct _SitSurfacePrivate
{
  cairo_region_t *opaque_region;
  cairo_rectangle_int_t opaque_rect; /* This is different from the region */

  SitDrawContext *attached_context;
  gpointer widget;

  SitColorState *color_state;
};

enum {
  LAYOUT,
  RENDER,
  EVENT,
  ENTER_MONITOR,
  LEAVE_MONITOR,
  LAST_SIGNAL
};

enum {
  PROP_0,
  PROP_CURSOR,
  PROP_DISPLAY,
  PROP_FRAME_CLOCK,
  PROP_MAPPED,
  PROP_WIDTH,
  PROP_HEIGHT,
  PROP_SCALE_FACTOR,
  PROP_SCALE,
  LAST_PROP
};

/* Global info */

static void sit_surface_finalize     (GObject      *object);

static void sit_surface_set_property (GObject      *object,
                                      guint         prop_id,
                                      const GValue *value,
                                      GParamSpec   *pspec);
static void sit_surface_get_property (GObject      *object,
                                      guint         prop_id,
                                      GValue       *value,
                                      GParamSpec   *pspec);

static void update_cursor               (SitDisplay *display,
                                         SitDevice  *device);

static void sit_surface_queue_set_is_mapped (SitSurface *surface,
                                             gboolean    is_mapped);


static guint signals[LAST_SIGNAL] = { 0 };
static GParamSpec *properties[LAST_PROP] = { NULL, };

G_DEFINE_ABSTRACT_TYPE_WITH_PRIVATE (SitSurface, sit_surface, G_TYPE_OBJECT)

static gboolean
sit_surface_real_beep (SitSurface *surface)
{
  return FALSE;
}

static SitDisplay *
get_display_for_surface (SitSurface *primary,
                         SitSurface *secondary)
{
  SitDisplay *display = primary->display;

  if (display)
    return display;

  display = secondary->display;

  if (display)
    return display;

  g_warning ("no display for surface, using default");
  return sit_display_get_default ();
}

static SitMonitor *
get_monitor_for_rect (SitDisplay          *display,
                      const SitRectangle  *rect,
                      void               (*get_bounds) (SitMonitor   *monitor,
                                                        SitRectangle *bounds))
{
  int biggest_area = G_MININT;
  SitMonitor *best_monitor = NULL;
  SitMonitor *monitor;
  SitRectangle workarea;
  SitRectangle intersection;
  GListModel *monitors;
  guint i;

  monitors = sit_display_get_monitors (display);
  for (i = 0; i < g_list_model_get_n_items (monitors); i++)
    {
      monitor = g_list_model_get_item (monitors, i);
      get_bounds (monitor, &workarea);

      if (sit_rectangle_intersect (&workarea, rect, &intersection))
        {
          if (intersection.width * intersection.height > biggest_area)
            {
              biggest_area = intersection.width * intersection.height;
              best_monitor = monitor;
            }
        }
      g_object_unref (monitor);
    }

  return best_monitor;
}

static int
get_anchor_x_sign (SitGravity anchor)
{
  switch (anchor)
    {
    case SIT_GRAVITY_STATIC:
    case SIT_GRAVITY_NORTH_WEST:
    case SIT_GRAVITY_WEST:
    case SIT_GRAVITY_SOUTH_WEST:
      return -1;

    default:
    case SIT_GRAVITY_NORTH:
    case SIT_GRAVITY_CENTER:
    case SIT_GRAVITY_SOUTH:
      return 0;

    case SIT_GRAVITY_NORTH_EAST:
    case SIT_GRAVITY_EAST:
    case SIT_GRAVITY_SOUTH_EAST:
      return 1;
    }
}

static int
get_anchor_y_sign (SitGravity anchor)
{
  switch (anchor)
    {
    case SIT_GRAVITY_STATIC:
    case SIT_GRAVITY_NORTH_WEST:
    case SIT_GRAVITY_NORTH:
    case SIT_GRAVITY_NORTH_EAST:
      return -1;

    default:
    case SIT_GRAVITY_WEST:
    case SIT_GRAVITY_CENTER:
    case SIT_GRAVITY_EAST:
      return 0;

    case SIT_GRAVITY_SOUTH_WEST:
    case SIT_GRAVITY_SOUTH:
    case SIT_GRAVITY_SOUTH_EAST:
      return 1;
    }
}

static int
maybe_flip_position (int       bounds_pos,
                     int       bounds_size,
                     int       rect_pos,
                     int       rect_size,
                     int       surface_size,
                     int       rect_sign,
                     int       surface_sign,
                     int       offset,
                     gboolean  flip,
                     gboolean *flipped)
{
  int primary;
  int secondary;

  *flipped = FALSE;
  primary = rect_pos + (1 + rect_sign) * rect_size / 2 + offset - (1 + surface_sign) * surface_size / 2;

  if (!flip || (primary >= bounds_pos && primary + surface_size <= bounds_pos + bounds_size))
    return primary;

  *flipped = TRUE;
  secondary = rect_pos + (1 - rect_sign) * rect_size / 2 - offset - (1 - surface_sign) * surface_size / 2;

  if ((secondary >= bounds_pos && secondary + surface_size <= bounds_pos + bounds_size) || primary > bounds_pos + bounds_size)
    return secondary;

  *flipped = FALSE;
  return primary;
}

SitMonitor *
sit_surface_get_layout_monitor (SitSurface      *surface,
                                SitPopupLayout  *layout,
                                void           (*get_bounds) (SitMonitor   *monitor,
                                                              SitRectangle *bounds))
{
  SitDisplay *display;
  SitRectangle root_rect;

  root_rect = *sit_popup_layout_get_anchor_rect (layout);
  sit_surface_get_root_coords (surface->parent,
                               root_rect.x,
                               root_rect.y,
                               &root_rect.x,
                               &root_rect.y);

  root_rect.width = MAX (1, root_rect.width);
  root_rect.height = MAX (1, root_rect.height);

  display = get_display_for_surface (surface, surface->transient_for);
  return get_monitor_for_rect (display, &root_rect, get_bounds);
}

void
sit_surface_layout_popup_helper (SitSurface     *surface,
                                 int             width,
                                 int             height,
                                 int             shadow_left,
                                 int             shadow_right,
                                 int             shadow_top,
                                 int             shadow_bottom,
                                 SitMonitor     *monitor,
                                 SitRectangle   *bounds,
                                 SitPopupLayout *layout,
                                 SitRectangle   *out_final_rect)
{
  SitRectangle root_rect;
  SitGravity rect_anchor;
  SitGravity surface_anchor;
  int rect_anchor_dx;
  int rect_anchor_dy;
  SitAnchorHints anchor_hints;
  SitRectangle final_rect;
  gboolean flipped_x;
  gboolean flipped_y;
  int x, y;

  g_return_if_fail (SIT_IS_POPUP (surface));

  root_rect = *sit_popup_layout_get_anchor_rect (layout);
  sit_surface_get_root_coords (surface->parent,
                               root_rect.x,
                               root_rect.y,
                               &root_rect.x,
                               &root_rect.y);

  rect_anchor = sit_popup_layout_get_rect_anchor (layout);
  surface_anchor = sit_popup_layout_get_surface_anchor (layout);
  sit_popup_layout_get_offset (layout, &rect_anchor_dx, &rect_anchor_dy);
  anchor_hints = sit_popup_layout_get_anchor_hints (layout);

  final_rect.width = width - shadow_left - shadow_right;
  final_rect.height = height - shadow_top - shadow_bottom;
  final_rect.x = maybe_flip_position (bounds->x,
                                      bounds->width,
                                      root_rect.x,
                                      root_rect.width,
                                      final_rect.width,
                                      get_anchor_x_sign (rect_anchor),
                                      get_anchor_x_sign (surface_anchor),
                                      rect_anchor_dx,
                                      anchor_hints & SIT_ANCHOR_FLIP_X,
                                      &flipped_x);
  final_rect.y = maybe_flip_position (bounds->y,
                                      bounds->height,
                                      root_rect.y,
                                      root_rect.height,
                                      final_rect.height,
                                      get_anchor_y_sign (rect_anchor),
                                      get_anchor_y_sign (surface_anchor),
                                      rect_anchor_dy,
                                      anchor_hints & SIT_ANCHOR_FLIP_Y,
                                      &flipped_y);

  if (anchor_hints & SIT_ANCHOR_SLIDE_X)
    {
      if (final_rect.x + final_rect.width > bounds->x + bounds->width)
        final_rect.x = bounds->x + bounds->width - final_rect.width;

      if (final_rect.x < bounds->x)
        final_rect.x = bounds->x;
    }

  if (anchor_hints & SIT_ANCHOR_SLIDE_Y)
    {
      if (final_rect.y + final_rect.height > bounds->y + bounds->height)
        final_rect.y = bounds->y + bounds->height - final_rect.height;

      if (final_rect.y < bounds->y)
        final_rect.y = bounds->y;
    }

  if (anchor_hints & SIT_ANCHOR_RESIZE_X)
    {
      if (final_rect.x < bounds->x)
        {
          final_rect.width -= bounds->x - final_rect.x;
          final_rect.x = bounds->x;
        }

      if (final_rect.x + final_rect.width > bounds->x + bounds->width)
        final_rect.width = bounds->x + bounds->width - final_rect.x;
    }

  if (anchor_hints & SIT_ANCHOR_RESIZE_Y)
    {
      if (final_rect.y < bounds->y)
        {
          final_rect.height -= bounds->y - final_rect.y;
          final_rect.y = bounds->y;
        }

      if (final_rect.y + final_rect.height > bounds->y + bounds->height)
        final_rect.height = bounds->y + bounds->height - final_rect.y;
    }

  final_rect.x -= shadow_left;
  final_rect.y -= shadow_top;
  final_rect.width += shadow_left + shadow_right;
  final_rect.height += shadow_top + shadow_bottom;

  sit_surface_get_origin (surface->parent, &x, &y);
  final_rect.x -= x;
  final_rect.y -= y;

  if (flipped_x)
    {
      rect_anchor = sit_gravity_flip_horizontally (rect_anchor);
      surface_anchor = sit_gravity_flip_horizontally (surface_anchor);
    }
  if (flipped_y)
    {
      rect_anchor = sit_gravity_flip_vertically (rect_anchor);
      surface_anchor = sit_gravity_flip_vertically (surface_anchor);
    }

  surface->popup.rect_anchor = rect_anchor;
  surface->popup.surface_anchor = surface_anchor;

  *out_final_rect = final_rect;
}

/* Since SitEvent is a GTypeInstance, GValue can only store it as a pointer,
 * and GClosure does not know how to handle its memory management. To avoid
 * the event going away in the middle of the signal emission, we provide a
 * marshaller that keeps the event alive for the duration of the closure.
 */
static void
sit_surface_event_marshaller (GClosure     *closure,
                              GValue       *return_value,
                              guint         n_param_values,
                              const GValue *param_values,
                              gpointer      invocation_hint,
                              gpointer      marshal_data)
{
  SitEvent *event = g_value_get_pointer (&param_values[1]);

  sit_event_ref (event);

  _sit_display_marshal_BOOLEAN__POINTER (closure,
                                 return_value,
                                 n_param_values,
                                 param_values,
                                 invocation_hint,
                                 marshal_data);


  sit_event_unref (event);
}

static void
sit_surface_event_marshallerv (GClosure *closure,
                               GValue   *return_value,
                               gpointer  instance,
                               va_list   args,
                               gpointer  marshal_data,
                               int       n_params,
                               GType    *param_types)
{
  va_list args_copy;
  SitEvent *event;

  G_VA_COPY (args_copy, args);
  event = va_arg (args_copy, gpointer);

  sit_event_ref (event);

  _sit_display_marshal_BOOLEAN__POINTERv (closure,
                                  return_value,
                                  instance,
                                  args,
                                  marshal_data,
                                  n_params,
                                  param_types);

  sit_event_unref (event);

  va_end (args_copy);
}

static void
sit_surface_init (SitSurface *surface)
{
  SitSurfacePrivate *priv = sit_surface_get_instance_private (surface);

  /* 0-initialization is good for all other fields. */

  surface->state = 0;
  surface->fullscreen_mode = SIT_FULLSCREEN_ON_CURRENT_MONITOR;
  surface->width = 1;
  surface->height = 1;

  surface->alpha = 255;

  surface->device_cursor = g_hash_table_new_full (NULL, NULL,
                                                 NULL, g_object_unref);

  surface->subsurfaces = g_ptr_array_new ();

  priv->color_state = sit_color_state_ref (sit_color_state_get_srgb ());
}

static double
sit_surface_real_get_scale (SitSurface *surface)
{
  return 1.0;
}

static void
sit_surface_default_get_buffer_size (SitSurface      *surface,
                                     SitDrawContext  *context,
                                     guint           *out_width,
                                     guint           *out_height)
{
  double scale = sit_surface_get_scale (surface);

  *out_width = ceil (scale * surface->width);
  *out_height = ceil (scale * surface->height);
}

static SitSubsurface *
sit_surface_real_create_subsurface (SitSurface *surface)
{
  SIT_DISPLAY_NOTE_FOR (sit_surface_get_display (surface), OFFLOAD,
                     "Subsurfaces not supported for %s", G_OBJECT_TYPE_NAME (surface));
  return NULL;
}

static void
sit_surface_default_set_opaque_region (SitSurface     *surface,
                                       cairo_region_t *region)
{
}

static void
sit_surface_constructed (GObject *object)
{
  G_GNUC_UNUSED SitSurface *surface = SIT_SURFACE (object);

  g_assert (surface->frame_clock != NULL);

  G_OBJECT_CLASS (sit_surface_parent_class)->constructed (object);
}

static void
sit_surface_class_init (SitSurfaceClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->constructed = sit_surface_constructed;
  object_class->finalize = sit_surface_finalize;
  object_class->set_property = sit_surface_set_property;
  object_class->get_property = sit_surface_get_property;

  klass->beep = sit_surface_real_beep;
  klass->get_scale = sit_surface_real_get_scale;
  klass->get_buffer_size = sit_surface_default_get_buffer_size;
  klass->create_subsurface = sit_surface_real_create_subsurface;
  klass->set_opaque_region = sit_surface_default_set_opaque_region;

  /**
   * SitSurface:cursor:
   *
   * The mouse pointer for the `SitSurface`.
   */
  properties[PROP_CURSOR] =
      g_param_spec_object ("cursor", NULL, NULL,
                           SIT_TYPE_CURSOR,
                           G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);

  /**
   * SitSurface:display:
   *
   * The `SitDisplay` connection of the surface.
   */
  properties[PROP_DISPLAY] =
      g_param_spec_object ("display", NULL, NULL,
                           SIT_TYPE_DISPLAY,
                           G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY | G_PARAM_STATIC_STRINGS);

  /**
   * SitSurface:frame-clock:
   *
   * The `SitFrameClock` of the surface.
   */
  properties[PROP_FRAME_CLOCK] =
      g_param_spec_object ("frame-clock", NULL, NULL,
                           SIT_TYPE_FRAME_CLOCK,
                           G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY | G_PARAM_STATIC_STRINGS);

  /**
   * SitSurface:mapped:
   *
   * Whether the surface is mapped.
   */
  properties[PROP_MAPPED] =
      g_param_spec_boolean ("mapped", NULL, NULL,
                            FALSE,
                            G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

  /**
   * SitSurface:width:
   *
   * The width of the surface in pixels.
   */
  properties[PROP_WIDTH] =
      g_param_spec_int ("width", NULL, NULL,
                        0, G_MAXINT, 0,
                        G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

  /**
   * SitSurface:height:
   *
   * The height of the surface, in pixels.
   */
  properties[PROP_HEIGHT] =
      g_param_spec_int ("height", NULL, NULL,
                        0, G_MAXINT, 0,
                        G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

  /**
   * SitSurface:scale-factor:
   *
   * The scale factor of the surface.
   *
   * The scale factor is the next larger integer,
   * compared to [property@Sit.Surface:scale].
   */
  properties[PROP_SCALE_FACTOR] =
      g_param_spec_int ("scale-factor", NULL, NULL,
                        1, G_MAXINT, 1,
                        G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

  /**
   * SitSurface:scale:
   *
   * The scale of the surface.
   *
   * Since: 4.12
   */
  properties[PROP_SCALE] =
      g_param_spec_double ("scale", NULL, NULL,
                        1., G_MAXDOUBLE, 1.,
                        G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

  g_object_class_install_properties (object_class, LAST_PROP, properties);

  /**
   * SitSurface::layout:
   * @surface: the `SitSurface`
   * @width: the current width
   * @height: the current height
   *
   * Emitted when the size of @surface is changed, or when relayout should
   * be performed.
   *
   * Surface size is reported in ”application pixels”, not
   * ”device pixels” (see sit_surface_get_scale_factor()).
   */
  signals[LAYOUT] =
    g_signal_new (g_intern_static_string ("layout"),
                  G_OBJECT_CLASS_TYPE (object_class),
                  G_SIGNAL_RUN_FIRST,
                  0,
                  NULL,
                  NULL,
                  _sit_display_marshal_VOID__INT_INT,
                  G_TYPE_NONE,
                  2,
                  G_TYPE_INT,
                  G_TYPE_INT);
  g_signal_set_va_marshaller (signals[LAYOUT],
                              G_OBJECT_CLASS_TYPE (object_class),
                              _sit_display_marshal_VOID__INT_INTv);

  /**
   * SitSurface::render:
   * @surface: the `SitSurface`
   * @region: the region that needs to be redrawn
   *
   * Emitted when part of the surface needs to be redrawn.
   *
   * Returns: %TRUE to indicate that the signal has been handled
   */
  signals[RENDER] =
    g_signal_new (g_intern_static_string ("render"),
                  G_OBJECT_CLASS_TYPE (object_class),
                  G_SIGNAL_RUN_LAST,
                  0,
                  g_signal_accumulator_true_handled,
                  NULL,
                  _sit_display_marshal_BOOLEAN__BOXED,
                  G_TYPE_BOOLEAN,
                  1,
                  CAIRO_GOBJECT_TYPE_REGION);
  g_signal_set_va_marshaller (signals[RENDER],
                              G_OBJECT_CLASS_TYPE (object_class),
                              _sit_display_marshal_BOOLEAN__BOXEDv);

  /**
   * SitSurface::event:
   * @surface: the `SitSurface`
   * @event: (type Sit.Event): an input event
   *
   * Emitted when SIT receives an input event for @surface.
   *
   * Returns: %TRUE to indicate that the event has been handled
   */
  signals[EVENT] =
    g_signal_new (g_intern_static_string ("event"),
                  G_OBJECT_CLASS_TYPE (object_class),
                  G_SIGNAL_RUN_LAST,
                  0,
                  g_signal_accumulator_true_handled,
                  NULL,
                  sit_surface_event_marshaller,
                  G_TYPE_BOOLEAN,
                  1,
                  G_TYPE_POINTER);
  g_signal_set_va_marshaller (signals[EVENT],
                              G_OBJECT_CLASS_TYPE (object_class),
                              sit_surface_event_marshallerv);

  /**
   * SitSurface::enter-monitor:
   * @surface: the `SitSurface`
   * @monitor: the monitor
   *
   * Emitted when @surface starts being present on the monitor.
   */
  signals[ENTER_MONITOR] =
    g_signal_new (g_intern_static_string ("enter-monitor"),
                  G_OBJECT_CLASS_TYPE (object_class),
                  G_SIGNAL_RUN_FIRST,
                  0,
                  NULL,
                  NULL,
                  NULL,
                  G_TYPE_NONE,
                  1,
                  SIT_TYPE_MONITOR);

  /**
   * SitSurface::leave-monitor:
   * @surface: the `SitSurface`
   * @monitor: the monitor
   *
   * Emitted when @surface stops being present on the monitor.
   */
  signals[LEAVE_MONITOR] =
    g_signal_new (g_intern_static_string ("leave-monitor"),
                  G_OBJECT_CLASS_TYPE (object_class),
                  G_SIGNAL_RUN_FIRST,
                  0,
                  NULL,
                  NULL,
                  NULL,
                  G_TYPE_NONE,
                  1,
                  SIT_TYPE_MONITOR);
}

static void
seat_removed_cb (SitDisplay *display,
                 SitSeat    *seat,
                 SitSurface  *surface)
{
  SitDevice *device = sit_seat_get_pointer (seat);

  surface->devices_inside = g_list_remove (surface->devices_inside, device);
  g_hash_table_remove (surface->device_cursor, device);
}

static void
sit_surface_finalize (GObject *object)
{
  SitSurface *surface = SIT_SURFACE (object);
  SitSurfacePrivate *priv = sit_surface_get_instance_private (surface);

  g_clear_handle_id (&surface->request_motion_id, g_source_remove);

  g_signal_handlers_disconnect_by_func (surface->display,
                                        seat_removed_cb, surface);

  if (!SIT_SURFACE_DESTROYED (surface))
    {
      g_warning ("losing last reference to undestroyed surface");
      _sit_surface_destroy (surface, FALSE);
    }

  g_clear_pointer (&surface->input_region, cairo_region_destroy);
  g_clear_object (&surface->cursor);
  g_clear_pointer (&surface->device_cursor, g_hash_table_destroy);
  g_clear_pointer (&surface->devices_inside, g_list_free);

  g_clear_object (&surface->display);

  g_clear_pointer (&priv->opaque_region, cairo_region_destroy);

  if (surface->parent)
    surface->parent->children = g_list_remove (surface->parent->children, surface);

  g_assert (surface->subsurfaces->len == 0);

  g_ptr_array_unref (surface->subsurfaces);

  g_clear_pointer (&priv->color_state, sit_color_state_unref);

  G_OBJECT_CLASS (sit_surface_parent_class)->finalize (object);
}

static void
sit_surface_set_property (GObject      *object,
                          guint         prop_id,
                          const GValue *value,
                          GParamSpec   *pspec)
{
  SitSurface *surface = SIT_SURFACE (object);

  switch (prop_id)
    {
    case PROP_CURSOR:
      sit_surface_set_cursor (surface, g_value_get_object (value));
      break;

    case PROP_DISPLAY:
      surface->display = g_value_dup_object (value);
      g_assert (surface->display != NULL);
      g_signal_connect (surface->display, "seat-removed",
                        G_CALLBACK (seat_removed_cb), surface);
      break;

    case PROP_FRAME_CLOCK:
      sit_surface_set_frame_clock (surface, SIT_FRAME_CLOCK (g_value_get_object (value)));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

#define SIT_SURFACE_IS_STICKY(surface) (((surface)->state & SIT_TOPLEVEL_STATE_STICKY))

static void
sit_surface_get_property (GObject    *object,
                          guint       prop_id,
                          GValue     *value,
                          GParamSpec *pspec)
{
  SitSurface *surface = SIT_SURFACE (object);

  switch (prop_id)
    {
    case PROP_CURSOR:
      g_value_set_object (value, sit_surface_get_cursor (surface));
      break;

    case PROP_DISPLAY:
      g_value_set_object (value, surface->display);
      break;

    case PROP_FRAME_CLOCK:
      g_value_set_object (value, surface->frame_clock);
      break;

    case PROP_MAPPED:
      g_value_set_boolean (value, SIT_SURFACE_IS_MAPPED (surface));
      break;

    case PROP_WIDTH:
      g_value_set_int (value, surface->width);
      break;

    case PROP_HEIGHT:
      g_value_set_int (value, surface->height);
      break;

    case PROP_SCALE_FACTOR:
      g_value_set_int (value, sit_surface_get_scale_factor (surface));
      break;

    case PROP_SCALE:
      g_value_set_double (value, sit_surface_get_scale (surface));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

void
_sit_surface_update_size (SitSurface *surface)
{
  SitSurfacePrivate *priv = sit_surface_get_instance_private (surface);

  if (priv->attached_context)
    sit_draw_context_surface_resized (priv->attached_context);

  g_object_notify (G_OBJECT (surface), "width");
  g_object_notify (G_OBJECT (surface), "height");
}

/**
 * sit_surface_new_toplevel: (constructor)
 * @display: the display to create the surface on
 *
 * Creates a new toplevel surface.
 *
 * Returns: (transfer full): the new `SitSurface`
 */
SitSurface *
sit_surface_new_toplevel (SitDisplay *display)
{
  g_return_val_if_fail (SIT_IS_DISPLAY (display), NULL);

  return g_object_new (SIT_DISPLAY_GET_CLASS (display)->toplevel_type,
                       "display", display,
                       NULL);
}

/**
 * sit_surface_new_popup: (constructor)
 * @parent: the parent surface to attach the surface to
 * @autohide: whether to hide the surface on outside clicks
 *
 * Create a new popup surface.
 *
 * The surface will be attached to @parent and can be positioned
 * relative to it using [method@Sit.Popup.present].
 *
 * Returns: (transfer full): a new `SitSurface`
 */
SitSurface *
sit_surface_new_popup (SitSurface *parent,
                       gboolean    autohide)
{
  SitSurface *surface;
  SitDisplay *display;

  g_return_val_if_fail (SIT_IS_SURFACE (parent), NULL);

  display = sit_surface_get_display (parent);

  surface = g_object_new (SIT_DISPLAY_GET_CLASS (display)->popup_type,
                         "display", display,
                         "parent", parent,
                         NULL);

  surface->autohide = autohide;

  return surface;
}

static void
update_pointer_info_foreach (SitDisplay           *display,
                             SitDevice            *device,
                             SitPointerSurfaceInfo *pointer_info,
                             gpointer              user_data)
{
  SitSurface *surface = user_data;

  if (pointer_info->surface_under_pointer == surface)
    {
      g_object_unref (pointer_info->surface_under_pointer);
      pointer_info->surface_under_pointer = NULL;
    }
}

static void
surface_remove_from_pointer_info (SitSurface  *surface,
                                  SitDisplay *display)
{
  _sit_display_pointer_info_foreach (display,
                                     update_pointer_info_foreach,
                                     surface);
}

/**
 * _sit_surface_destroy_hierarchy:
 * @surface: a `SitSurface`
 * @recursing_native: If %TRUE, then this is being called because a native
 *   parent was destroyed. This generally means that the call to the windowing
 *   system to destroy the surface can be omitted, since it will be destroyed
 *   as a result of the parent being destroyed. Unless @foreign_destroy.
 * @foreign_destroy: If %TRUE, the surface or a parent was destroyed by some
 *   external agency. The surface has already been destroyed and no windowing
 *   system calls should be made. (This may never happen for some windowing
 *   systems.)
 *
 * Internal function to destroy a surface. Like sit_surface_destroy(),
 * but does not drop the reference count created by sit_surface_new().
 */
static void
_sit_surface_destroy_hierarchy (SitSurface *surface,
                                gboolean    foreign_destroy)
{
  G_GNUC_UNUSED SitSurfacePrivate *priv = sit_surface_get_instance_private (surface);

  g_return_if_fail (SIT_IS_SURFACE (surface));

  if (SIT_SURFACE_DESTROYED (surface))
    return;

  if (priv->attached_context)
    {
      sit_draw_context_detach (priv->attached_context);
      g_assert (priv->attached_context == NULL);
    }

  SIT_SURFACE_GET_CLASS (surface)->destroy (surface, foreign_destroy);

  if (surface->gl_paint_context)
    {
      /* Make sure to destroy if current */
      g_object_run_dispose (G_OBJECT (surface->gl_paint_context));
      g_object_unref (surface->gl_paint_context);
      surface->gl_paint_context = NULL;
    }

  if (surface->frame_clock)
    {
      if (surface->parent == NULL)
        g_object_run_dispose (G_OBJECT (surface->frame_clock));
      sit_surface_set_frame_clock (surface, NULL);
    }

  _sit_surface_clear_update_area (surface);

  g_clear_handle_id (&surface->set_is_mapped_source_id, g_source_remove);
  surface->is_mapped = FALSE;
  surface->pending_is_mapped = FALSE;

  surface->destroyed = TRUE;

  surface_remove_from_pointer_info (surface, surface->display);

  if (SIT_IS_TOPLEVEL (surface))
    g_object_notify (G_OBJECT (surface), "state");
  g_object_notify_by_pspec (G_OBJECT (surface), properties[PROP_MAPPED]);
}

/**
 * _sit_surface_destroy:
 * @surface: a `SitSurface`
 * @foreign_destroy: If %TRUE, the surface or a parent was destroyed by some
 *   external agency. The surface has already been destroyed and no windowing
 *   system calls should be made. (This may never happen for some windowing
 *   systems.)
 *
 * Internal function to destroy a surface. Like sit_surface_destroy(),
 * but does not drop the reference count created by sit_surface_new().
 */
void
_sit_surface_destroy (SitSurface *surface,
                      gboolean   foreign_destroy)
{
  _sit_surface_destroy_hierarchy (surface, foreign_destroy);
}

/**
 * sit_surface_destroy:
 * @surface: a `SitSurface`
 *
 * Destroys the window system resources associated with @surface and
 * decrements @surface's reference count.
 *
 * The window system resources for all children of @surface are also
 * destroyed, but the children’s reference counts are not decremented.
 *
 * Note that a surface will not be destroyed automatically when its
 * reference count reaches zero. You must call this function yourself
 * before that happens.
 */
void
sit_surface_destroy (SitSurface *surface)
{
  _sit_surface_destroy_hierarchy (surface, FALSE);
  g_object_unref (surface);
}

void
sit_surface_set_widget (SitSurface *self,
                        gpointer    widget)
{
  SitSurfacePrivate *priv = sit_surface_get_instance_private (self);

  priv->widget = widget;
}

gpointer
sit_surface_get_widget (SitSurface *self)
{
  SitSurfacePrivate *priv = sit_surface_get_instance_private (self);

  return priv->widget;
}

/**
 * sit_surface_get_display:
 * @surface: a `SitSurface`
 *
 * Gets the `SitDisplay` associated with a `SitSurface`.
 *
 * Returns: (transfer none): the `SitDisplay` associated with @surface
 */
SitDisplay *
sit_surface_get_display (SitSurface *surface)
{
  g_return_val_if_fail (SIT_IS_SURFACE (surface), NULL);

  return surface->display;
}
/**
 * sit_surface_is_destroyed:
 * @surface: a `SitSurface`
 *
 * Check to see if a surface is destroyed.
 *
 * Returns: %TRUE if the surface is destroyed
 */
gboolean
sit_surface_is_destroyed (SitSurface *surface)
{
  return SIT_SURFACE_DESTROYED (surface);
}

/**
 * sit_surface_get_mapped:
 * @surface: a `SitSurface`
 *
 * Checks whether the surface has been mapped.
 *
 * A surface is mapped with [method@Sit.Toplevel.present]
 * or [method@Sit.Popup.present].
 *
 * Returns: %TRUE if the surface is mapped
 */
gboolean
sit_surface_get_mapped (SitSurface *surface)
{
  g_return_val_if_fail (SIT_IS_SURFACE (surface), FALSE);

  return SIT_SURFACE_IS_MAPPED (surface);
}

gboolean
sit_surface_get_gl_is_srgb (SitSurface *self)
{
  return self->is_srgb;
}

SitGLContext *
sit_surface_get_paint_gl_context (SitSurface  *surface,
                                  GError     **error)
{
  if (!sit_display_prepare_gl (surface->display, error))
    return NULL;

  if (surface->gl_paint_context == NULL)
    {
      surface->gl_paint_context = sit_surface_create_gl_context (surface, error);
      if (surface->gl_paint_context == NULL)
        return NULL;
    }

  if (!sit_gl_context_realize (surface->gl_paint_context, error))
    {
      g_clear_object (&surface->gl_paint_context);
      return NULL;
    }

  return surface->gl_paint_context;
}

/**
 * sit_surface_create_gl_context:
 * @surface: a `SitSurface`
 * @error: return location for an error
 *
 * Creates a new `SitGLContext` for the `SitSurface`.
 *
 * The context is disconnected from any particular surface or surface.
 * If the creation of the `SitGLContext` failed, @error will be set.
 * Before using the returned `SitGLContext`, you will need to
 * call [method@Sit.GLContext.make_current] or [method@Sit.GLContext.realize].
 *
 * Returns: (transfer full): the newly created `SitGLContext`
 */
SitGLContext *
sit_surface_create_gl_context (SitSurface   *surface,
                               GError      **error)
{
  g_return_val_if_fail (SIT_IS_SURFACE (surface), NULL);
  g_return_val_if_fail (error == NULL || *error == NULL, NULL);

  if (!sit_display_prepare_gl (surface->display, error))
    return NULL;

  return sit_gl_context_new (surface->display, surface, FALSE);
}

/**
 * sit_surface_create_cairo_context:
 * @surface: a `SitSurface`
 *
 * Creates a new `SitCairoContext` for rendering on @surface.
 *
 * Returns: (transfer full): the newly created `SitCairoContext`
 *
 * Deprecated: 4.18: Drawing content with Cairo should be done via
 *   Cairo rendernodes, not by using the Cairo renderer.
 */
SitCairoContext *
sit_surface_create_cairo_context (SitSurface *surface)
{
  SitDisplay *display;

  g_return_val_if_fail (SIT_IS_SURFACE (surface), NULL);

  display = surface->display;

  return g_object_new (SIT_DISPLAY_GET_CLASS (display)->cairo_context_type,
                       "surface", surface,
                       NULL);
}

/**
 * sit_surface_create_vulkan_context:
 * @surface: a `SitSurface`
 * @error: return location for an error
 *
 * Sets an error and returns %NULL.
 *
 * Returns: (transfer full): %NULL
 *
 * Deprecated: 4.14: SIT does not expose any Vulkan internals. This
 *   function is a leftover that was accidentally exposed.
 */
SitVulkanContext *
sit_surface_create_vulkan_context (SitSurface  *surface,
                                   GError    **error)
{
  g_set_error (error, SIT_VULKAN_ERROR, SIT_VULKAN_ERROR_UNSUPPORTED,
               "SIT does not expose Vulkan internals.");
  return FALSE;
}

static gboolean
sit_surface_is_toplevel_frozen (SitSurface *surface)
{
  return surface->update_and_descendants_freeze_count > 0;
}

static void
sit_surface_schedule_update (SitSurface *surface)
{
  SitFrameClock *frame_clock;

  g_return_if_fail (surface);

  surface->pending_phases |= SIT_FRAME_CLOCK_PHASE_PAINT;

  if (surface->update_freeze_count ||
      sit_surface_is_toplevel_frozen (surface))
    return;

  /* If there's no frame clock (a foreign surface), then the invalid
   * region will just stick around unless sit_surface_process_updates()
   * is called.
   */
  frame_clock = sit_surface_get_frame_clock (surface);
  if (frame_clock)
    sit_frame_clock_request_phase (sit_surface_get_frame_clock (surface),
                                   SIT_FRAME_CLOCK_PHASE_PAINT);
}

static void
sit_surface_layout_on_clock (SitFrameClock *clock,
                             void          *data)
{
  SitSurface *surface = SIT_SURFACE (data);
  SitSurfaceClass *class;

  g_return_if_fail (SIT_IS_SURFACE (surface));

  if (SIT_SURFACE_DESTROYED (surface))
    return;

  if (!SIT_SURFACE_IS_MAPPED (surface))
    return;

  surface->pending_phases &= ~SIT_FRAME_CLOCK_PHASE_LAYOUT;

  class = SIT_SURFACE_GET_CLASS (surface);
  if (class->compute_size)
    {
      if (class->compute_size (surface))
        return;
    }

  g_signal_emit (surface, signals[LAYOUT], 0, surface->width, surface->height);
}

/**
 * sit_surface_request_layout:
 * @surface: a `SitSurface`
 *
 * Request a layout phase from the surface's frame clock.
 *
 * See [method@Sit.FrameClock.request_phase].
 */
void
sit_surface_request_layout (SitSurface *surface)
{
  SitSurfaceClass *class;
  SitFrameClock *frame_clock;

  class = SIT_SURFACE_GET_CLASS (surface);
  if (class->request_layout)
    class->request_layout (surface);

  frame_clock = sit_surface_get_frame_clock (surface);
  g_return_if_fail (frame_clock);

  sit_frame_clock_request_phase (frame_clock,
                                 SIT_FRAME_CLOCK_PHASE_LAYOUT);
}

static void
sit_surface_paint_on_clock (SitFrameClock *clock,
                            void          *data)
{
  SitSurface *surface = SIT_SURFACE (data);
  cairo_region_t *expose_region;

  g_return_if_fail (SIT_IS_SURFACE (surface));

  if (SIT_SURFACE_DESTROYED (surface) ||
      !surface->update_area ||
      surface->update_freeze_count ||
      sit_surface_is_toplevel_frozen (surface))
    return;

  surface->pending_phases &= ~SIT_FRAME_CLOCK_PHASE_PAINT;
  expose_region = surface->update_area;
  surface->update_area = NULL;

  if (SIT_SURFACE_IS_MAPPED (surface))
    {
      gboolean handled;

      g_object_ref (surface);

      g_signal_emit (surface, signals[RENDER], 0, expose_region, &handled);

      g_object_unref (surface);
    }

  cairo_region_destroy (expose_region);
}

/*
 * sit_surface_invalidate_rect:
 * @surface: a `SitSurface`
 * @rect: (nullable): rectangle to invalidate or %NULL to
 *   invalidate the whole surface
 *
 * Invalidate a rectangular region of @surface.
 *
 * This is a convenience wrapper around
 * [method@Sit.Surface.invalidate_region].
 */
void
sit_surface_invalidate_rect (SitSurface        *surface,
                             const SitRectangle *rect)
{
  SitRectangle surface_rect;
  cairo_region_t *region;

  g_return_if_fail (SIT_IS_SURFACE (surface));

  if (!SIT_SURFACE_IS_MAPPED (surface))
    return;

  if (!rect)
    {
      surface_rect.x = 0;
      surface_rect.y = 0;
      surface_rect.width = surface->width;
      surface_rect.height = surface->height;
      rect = &surface_rect;
    }

  region = cairo_region_create_rectangle (rect);
  sit_surface_invalidate_region (surface, region);
  cairo_region_destroy (region);
}

static void
impl_surface_add_update_area (SitSurface     *impl_surface,
                              cairo_region_t *region)
{
  if (impl_surface->update_area)
    cairo_region_union (impl_surface->update_area, region);
  else
    {
      impl_surface->update_area = cairo_region_copy (region);
      sit_surface_schedule_update (impl_surface);
    }
}

/**
 * sit_surface_queue_render:
 * @surface: a `SitSurface`
 *
 * Forces a [signal@Sit.Surface::render] signal emission for @surface
 * to be scheduled.
 *
 * This function is useful for implementations that track invalid
 * regions on their own.
 */
void
sit_surface_queue_render (SitSurface *surface)
{
  cairo_region_t *region;

  g_return_if_fail (SIT_IS_SURFACE (surface));

  region = cairo_region_create ();
  impl_surface_add_update_area (surface, region);
  cairo_region_destroy (region);
}

/*
 * sit_surface_invalidate_region:
 * @surface: a `SitSurface`
 * @region: a `cairo_region_t`
 *
 * Adds @region to the update area for @surface.
 *
 * The update area is the region that needs to be redrawn,
 * or “dirty region.”
 *
 * SIT will process all updates whenever the frame clock schedules
 * a redraw, so there’s no need to do forces redraws manually, you
 * just need to invalidate regions that you know should be redrawn.
 */
void
sit_surface_invalidate_region (SitSurface          *surface,
                               const cairo_region_t *region)
{
  cairo_region_t *visible_region;
  cairo_rectangle_int_t r;

  g_return_if_fail (SIT_IS_SURFACE (surface));

  if (!SIT_SURFACE_IS_MAPPED (surface))
    return;

  if (cairo_region_is_empty (region))
    return;

  r.x = 0;
  r.y = 0;
  r.width = surface->width;
  r.height = surface->height;

  visible_region = cairo_region_copy (region);

  cairo_region_intersect_rectangle (visible_region, &r);
  impl_surface_add_update_area (surface, visible_region);

  cairo_region_destroy (visible_region);
}

/*
 * _sit_surface_clear_update_area:
 * @surface: a `SitSurface`
 *
 * Internal function to clear the update area for a surface.
 * This is called when the surface is hidden or destroyed.
 */
void
_sit_surface_clear_update_area (SitSurface *surface)
{
  g_return_if_fail (SIT_IS_SURFACE (surface));

  if (surface->update_area)
    {
      cairo_region_destroy (surface->update_area);
      surface->update_area = NULL;
    }
}

/*
 * sit_surface_freeze_updates:
 * @surface: a `SitSurface`
 *
 * Temporarily freezes a surface such that it won’t receive expose
 * events.  The surface will begin receiving expose events again when
 * sit_surface_thaw_updates() is called. If sit_surface_freeze_updates()
 * has been called more than once, sit_surface_thaw_updates() must be
 * called an equal number of times to begin processing exposes.
 */
void
sit_surface_freeze_updates (SitSurface *surface)
{
  g_return_if_fail (SIT_IS_SURFACE (surface));

  if (SIT_DISPLAY_NOTE_ENABLED (NO_VSYNC))
    return;

  surface->update_freeze_count++;
  if (surface->update_freeze_count == 1)
    _sit_frame_clock_uninhibit_freeze (surface->frame_clock);
}

static gboolean
request_motion_cb (void *data)
{
  SitSurface *surface = SIT_SURFACE (data);
  SitFrameClock *clock = sit_surface_get_frame_clock (surface);

  if (clock)
    sit_frame_clock_request_phase (clock, SIT_FRAME_CLOCK_PHASE_FLUSH_EVENTS);
  surface->request_motion_id = 0;

  return G_SOURCE_REMOVE;
}


/*
 * sit_surface_thaw_updates:
 * @surface: a `SitSurface`
 *
 * Thaws a surface frozen with sit_surface_freeze_updates(). Note that this
 * will not necessarily schedule updates if the surface freeze count reaches
 * zero.
 */
void
sit_surface_thaw_updates (SitSurface *surface)
{
  g_return_if_fail (SIT_IS_SURFACE (surface));

  if (SIT_DISPLAY_NOTE_ENABLED (NO_VSYNC))
    return;

  g_return_if_fail (surface->update_freeze_count > 0);

  if (--surface->update_freeze_count == 0)
    {
      SitFrameClock *frame_clock = surface->frame_clock;

      _sit_frame_clock_inhibit_freeze (frame_clock);

      if (surface->pending_phases)
        sit_frame_clock_request_phase (frame_clock, surface->pending_phases);

      if (surface->request_motion && surface->request_motion_id == 0)
        {
          surface->request_motion_id =
            g_idle_add_full (SIT_PRIORITY_REDRAW + 20, request_motion_cb, surface, NULL);
          sit_source_set_static_name_by_id (surface->request_motion_id, "[sit] request_motion_cb");
        }
    }
}

/*
 * sit_surface_constrain_size:
 * @geometry: a `SitGeometry` structure
 * @flags: a mask indicating what portions of @geometry are set
 * @width: desired width of surface
 * @height: desired height of the surface
 * @new_width: (out): location to store resulting width
 * @new_height: (out): location to store resulting height
 *
 * Constrains a desired width and height according to a
 * set of geometry hints (such as minimum and maximum size).
 */
void
sit_surface_constrain_size (SitGeometry    *geometry,
                            SitSurfaceHints  flags,
                            int             width,
                            int             height,
                            int            *new_width,
                            int            *new_height)
{
  /* This routine is partially borrowed from fvwm.
   *
   * Copyright 1993, Robert Nation
   *     You may use this code for any purpose, as long as the original
   *     copyright remains in the source code and all documentation
   *
   * which in turn borrows parts of the algorithm from uwm
   */
  int min_width = 0;
  int min_height = 0;
  int max_width = G_MAXINT;
  int max_height = G_MAXINT;

  if (flags & SIT_HINT_MIN_SIZE)
    {
      min_width = geometry->min_width;
      min_height = geometry->min_height;
    }

  if (flags & SIT_HINT_MAX_SIZE)
    {
      max_width = geometry->max_width ;
      max_height = geometry->max_height;
    }

  /* clamp width and height to min and max values
   */
  width = CLAMP (width, min_width, max_width);
  height = CLAMP (height, min_height, max_height);

  *new_width = width;
  *new_height = height;
}

/**
 * sit_surface_get_device_position:
 * @surface: a `SitSurface`
 * @device: pointer `SitDevice` to query to
 * @x: (out) (optional): return location for the X coordinate of @device
 * @y: (out) (optional): return location for the Y coordinate of @device
 * @mask: (out) (optional): return location for the modifier mask
 *
 * Obtains the current device position and modifier state.
 *
 * The position is given in coordinates relative to the upper
 * left corner of @surface.
 *
 * Return: %TRUE if the device is over the surface
 */
gboolean
sit_surface_get_device_position (SitSurface       *surface,
                                 SitDevice       *device,
                                 double          *x,
                                 double          *y,
                                 SitModifierType *mask)
{
  double tmp_x, tmp_y;
  SitModifierType tmp_mask;
  gboolean ret;

  g_return_val_if_fail (SIT_IS_SURFACE (surface), FALSE);
  g_return_val_if_fail (SIT_IS_DEVICE (device), FALSE);
  g_return_val_if_fail (sit_device_get_source (device) != SIT_SOURCE_KEYBOARD, FALSE);

  tmp_x = 0;
  tmp_y = 0;
  tmp_mask = 0;

  ret = SIT_SURFACE_GET_CLASS (surface)->get_device_state (surface,
                                                           device,
                                                           &tmp_x, &tmp_y,
                                                           &tmp_mask);

  if (x)
    *x = tmp_x;
  if (y)
    *y = tmp_y;
  if (mask)
    *mask = tmp_mask;

  return ret;
}

/**
 * sit_surface_hide:
 * @surface: a `SitSurface`
 *
 * Hide the surface.
 *
 * For toplevel surfaces, withdraws them, so they will no longer be
 * known to the window manager; for all surfaces, unmaps them, so
 * they won’t be displayed. Normally done automatically as
 * part of [sit_widget_hide()](../sit/method.Widget.hide.html).
 */
void
sit_surface_hide (SitSurface *surface)
{
  gboolean was_mapped;

  g_return_if_fail (SIT_IS_SURFACE (surface));

  if (surface->destroyed)
    return;

  was_mapped = SIT_SURFACE_IS_MAPPED (surface);

  sit_surface_queue_set_is_mapped (surface, FALSE);

  if (was_mapped)
    {
      SitDisplay *display;
      SitSeat *seat;
      GList *devices, *d;

      /* May need to break grabs on children */
      display = surface->display;
      seat = sit_display_get_default_seat (display);
      if (seat)
        {
          devices = sit_seat_get_devices (seat, SIT_SEAT_CAPABILITY_ALL);
          devices = g_list_prepend (devices, sit_seat_get_keyboard (seat));
          devices = g_list_prepend (devices, sit_seat_get_pointer (seat));
        }
      else
        devices = NULL;

      for (d = devices; d; d = d->next)
        {
          SitDevice *device = d->data;

          if (_sit_display_end_device_grab (display,
                                            device,
                                            _sit_display_get_next_serial (display),
                                            surface,
                                            TRUE))
            {
G_GNUC_BEGIN_IGNORE_DEPRECATIONS
              sit_device_ungrab (device, SIT_CURRENT_TIME);
G_GNUC_END_IGNORE_DEPRECATIONS
            }
        }

      g_list_free (devices);
    }

  SIT_SURFACE_GET_CLASS (surface)->hide (surface);

  surface->popup.rect_anchor = 0;
  surface->popup.surface_anchor = 0;
  surface->x = 0;
  surface->y = 0;
}

static void
sit_surface_set_cursor_internal (SitSurface *surface,
                                 SitDevice *device,
                                 SitCursor *cursor)
{
  SitPointerSurfaceInfo *pointer_info;

  if (SIT_SURFACE_DESTROYED (surface))
    return;

  g_assert (surface->display == sit_device_get_display (device));

  pointer_info = _sit_display_get_pointer_info (surface->display, device);

  if (surface == pointer_info->surface_under_pointer)
    update_cursor (surface->display, device);
}

/**
 * sit_surface_get_cursor:
 * @surface: a `SitSurface`
 *
 * Retrieves a `SitCursor` pointer for the cursor currently set on the
 * `SitSurface`.
 *
 * If the return value is %NULL then there is no custom cursor set on
 * the surface, and it is using the cursor for its parent surface.
 *
 * Use [method@Sit.Surface.set_cursor] to unset the cursor of the surface.
 *
 * Returns: (nullable) (transfer none): a `SitCursor`
 */
SitCursor *
sit_surface_get_cursor (SitSurface *surface)
{
  g_return_val_if_fail (SIT_IS_SURFACE (surface), NULL);

  return surface->cursor;
}

/**
 * sit_surface_set_cursor:
 * @surface: a `SitSurface`
 * @cursor: (nullable): a `SitCursor`
 *
 * Sets the default mouse pointer for a `SitSurface`.
 *
 * Passing %NULL for the @cursor argument means that @surface will use
 * the cursor of its parent surface. Most surfaces should use this default.
 * Note that @cursor must be for the same display as @surface.
 *
 * Use [ctor@Sit.Cursor.new_from_name] or [ctor@Sit.Cursor.new_from_texture]
 * to create the cursor. To make the cursor invisible, use %SIT_BLANK_CURSOR.
 */
void
sit_surface_set_cursor (SitSurface *surface,
                        SitCursor  *cursor)
{
  g_return_if_fail (SIT_IS_SURFACE (surface));

  if (surface->cursor)
    {
      g_object_unref (surface->cursor);
      surface->cursor = NULL;
    }

  if (!SIT_SURFACE_DESTROYED (surface))
    {
      SitDevice *device;
      GList *seats, *s;

      if (cursor)
        surface->cursor = g_object_ref (cursor);

      seats = sit_display_list_seats (surface->display);

      for (s = seats; s; s = s->next)
        {
          GList *devices, *d;

          device = sit_seat_get_pointer (s->data);
          sit_surface_set_cursor_internal (surface, device, surface->cursor);

          devices = sit_seat_get_devices (s->data, SIT_SEAT_CAPABILITY_TABLET_STYLUS);
          for (d = devices; d; d = d->next)
            {
              device = d->data;
              sit_surface_set_cursor_internal (surface, device, surface->cursor);
            }
          g_list_free (devices);
        }

      g_list_free (seats);
      g_object_notify_by_pspec (G_OBJECT (surface), properties[PROP_CURSOR]);
    }
}

/**
 * sit_surface_get_device_cursor:
 * @surface: a `SitSurface`
 * @device: a pointer `SitDevice`
 *
 * Retrieves a `SitCursor` pointer for the @device currently set on the
 * specified `SitSurface`.
 *
 * If the return value is %NULL then there is no custom cursor set on the
 * specified surface, and it is using the cursor for its parent surface.
 *
 * Use [method@Sit.Surface.set_cursor] to unset the cursor of the surface.
 *
 * Returns: (nullable) (transfer none): a `SitCursor`
 */
SitCursor *
sit_surface_get_device_cursor (SitSurface *surface,
                               SitDevice  *device)
{
  g_return_val_if_fail (SIT_IS_SURFACE (surface), NULL);
  g_return_val_if_fail (SIT_IS_DEVICE (device), NULL);
  g_return_val_if_fail (sit_device_get_source (device) != SIT_SOURCE_KEYBOARD, NULL);

  return g_hash_table_lookup (surface->device_cursor, device);
}

/**
 * sit_surface_set_device_cursor:
 * @surface: a `SitSurface`
 * @device: a pointer `SitDevice`
 * @cursor: a `SitCursor`
 *
 * Sets a specific `SitCursor` for a given device when it gets inside @surface.
 *
 * Passing %NULL for the @cursor argument means that @surface will use the
 * cursor of its parent surface. Most surfaces should use this default.
 *
 * Use [ctor@Sit.Cursor.new_from_name] or [ctor@Sit.Cursor.new_from_texture]
 * to create the cursor. To make the cursor invisible, use %SIT_BLANK_CURSOR.
 */
void
sit_surface_set_device_cursor (SitSurface *surface,
                               SitDevice  *device,
                               SitCursor  *cursor)
{
  g_return_if_fail (SIT_IS_SURFACE (surface));
  g_return_if_fail (SIT_IS_DEVICE (device));
  g_return_if_fail (sit_device_get_source (device) != SIT_SOURCE_KEYBOARD);

  if (!cursor)
    g_hash_table_remove (surface->device_cursor, device);
  else
    g_hash_table_replace (surface->device_cursor, device, g_object_ref (cursor));

  sit_surface_set_cursor_internal (surface, device, cursor);
}

/*
 * sit_surface_get_geometry:
 * @surface: a `SitSurface`
 * @x: (out) (optional): return location for X coordinate of surface (relative to its parent)
 * @y: (out) (optional): return location for Y coordinate of surface (relative to its parent)
 * @width: (out) (optional): return location for width of surface
 * @height: (out) (optional): return location for height of surface
 *
 * Get the geometry of the surface.
 *
 * The X and Y coordinates returned are relative to the parent surface
 * of @surface, which for toplevels usually means relative to the
 * surface decorations (titlebar, etc.) rather than relative to the
 * root window (screen-size background window).
 *
 * On the X11 platform, the geometry is obtained from the X server, so
 * reflects the latest position of @surface; this may be out-of-sync with
 * the position of @surface delivered in the most-recently-processed
 * `SitEventConfigure`. [method@Sit.Surface.get_position] in contrast gets
 * the position from the most recent configure event.
 *
 * Any of the return location arguments to this function may be %NULL,
 * if you aren’t interested in getting the value of that field.
 *
 * Note: If @surface is not a toplevel, it is much better to call
 * [method@Sit.Surface.get_position], [method@Sit.Surface.get_width] and
 * [method@Sit.Surface.get_height] instead, because it avoids the roundtrip
 * to the X server and because these functions support the full 32-bit
 * coordinate space, whereas sit_surface_get_geometry() is restricted to
 * the 16-bit coordinates of X11.
 */
void
sit_surface_get_geometry (SitSurface *surface,
                          int        *x,
                          int        *y,
                          int        *width,
                          int        *height)
{
  g_return_if_fail (SIT_IS_SURFACE (surface));

  if (SIT_SURFACE_DESTROYED (surface))
    return;

  SIT_SURFACE_GET_CLASS (surface)->get_geometry (surface, x, y, width, height);
}

/**
 * sit_surface_get_width:
 * @surface: a `SitSurface`
 *
 * Returns the width of the given @surface.
 *
 * Surface size is reported in ”application pixels”, not
 * ”device pixels” (see [method@Sit.Surface.get_scale_factor]).
 *
 * Returns: The width of @surface
 */
int
sit_surface_get_width (SitSurface *surface)
{
  g_return_val_if_fail (SIT_IS_SURFACE (surface), 0);

  return surface->width;
}

/**
 * sit_surface_get_height:
 * @surface: a `SitSurface`
 *
 * Returns the height of the given @surface.
 *
 * Surface size is reported in ”application pixels”, not
 * ”device pixels” (see [method@Sit.Surface.get_scale_factor]).
 *
 * Returns: The height of @surface
 */
int
sit_surface_get_height (SitSurface *surface)
{
  g_return_val_if_fail (SIT_IS_SURFACE (surface), 0);

  return surface->height;
}

/*
 * sit_surface_get_origin:
 * @surface: a `SitSurface`
 * @x: (out): return location for X coordinate
 * @y: (out): return location for Y coordinate
 *
 * Obtains the position of a surface in root window coordinates.
 *
 * (Compare with sit_surface_get_position() and
 * sit_surface_get_geometry() which return the position
 * of a surface relative to its parent surface.)
 */
void
sit_surface_get_origin (SitSurface *surface,
                        int        *x,
                        int        *y)
{
  g_return_if_fail (SIT_IS_SURFACE (surface));

  sit_surface_get_root_coords (surface, 0, 0, x, y);
}

/*
 * sit_surface_get_root_coords:
 * @surface: a `SitSurface`
 * @x: X coordinate in surface
 * @y: Y coordinate in surface
 * @root_x: (out): return location for X coordinate
 * @root_y: (out): return location for Y coordinate
 *
 * Obtains the position of a surface position in root
 * window coordinates. This is similar to
 * sit_surface_get_origin() but allows you to pass
 * in any position in the surface, not just the origin.
 */
void
sit_surface_get_root_coords (SitSurface *surface,
                             int        x,
                             int        y,
                             int       *root_x,
                             int       *root_y)
{
  g_return_if_fail (SIT_IS_SURFACE (surface));

  if (SIT_SURFACE_DESTROYED (surface))
    {
      *root_x = 0;
      *root_y = 0;
      return;
    }

  SIT_SURFACE_GET_CLASS (surface)->get_root_coords (surface, x, y, root_x, root_y);
}

/**
 * sit_surface_set_input_region:
 * @surface: a `SitSurface`
 * @region: (nullable): region of surface to be reactive,
 *   or %NULL to make the entire surface reactive
 *
 * Apply the region to the surface for the purpose of event
 * handling.
 *
 * Mouse events which happen while the pointer position corresponds
 * to an unset bit in the mask will be passed on the surface below
 * @surface.
 *
 * An input region is typically used with RGBA surfaces. The alpha
 * channel of the surface defines which pixels are invisible and
 * allows for nicely antialiased borders, and the input region
 * controls where the surface is “clickable”.
 *
 * Use [method@Sit.Display.supports_input_shapes] to find out if
 * a particular backend supports input regions.
 */
void
sit_surface_set_input_region (SitSurface     *surface,
                              cairo_region_t *region)
{
  g_return_if_fail (SIT_IS_SURFACE (surface));

  if (SIT_SURFACE_DESTROYED (surface))
    return;

  if (cairo_region_equal (surface->input_region, region))
    return;

  if (surface->input_region)
    cairo_region_destroy (surface->input_region);

  if (region)
    surface->input_region = cairo_region_copy (region);
  else
    surface->input_region = NULL;

  SIT_SURFACE_GET_CLASS (surface)->set_input_region (surface, surface->input_region);
}

static void
update_cursor (SitDisplay *display,
               SitDevice  *device)
{
  SitSurface *cursor_surface;
  SitSurface *pointer_surface;
  SitPointerSurfaceInfo *pointer_info;
  SitDisplayDeviceGrabInfo *grab;
  SitCursor *cursor;

  g_assert (display);
  g_assert (device);

  pointer_info = _sit_display_get_pointer_info (display, device);
  pointer_surface = pointer_info->surface_under_pointer;

  /* We ignore the serials here and just pick the last grab
     we've sent, as that would shortly be used anyway. */
  grab = _sit_display_get_last_device_grab (display, device);
  if (grab != NULL)
    {
      /* use the cursor from the grab surface */
      cursor_surface = grab->surface;
    }
  else
    {
      /* otherwise use the cursor from the pointer surface */
      cursor_surface = pointer_surface;
    }

  cursor = g_hash_table_lookup (cursor_surface->device_cursor, device);

  if (!cursor)
    cursor = cursor_surface->cursor;

  SIT_DEVICE_GET_CLASS (device)->set_surface_cursor (device, pointer_surface, cursor);
}

/**
 * sit_surface_beep:
 * @surface: a toplevel `SitSurface`
 *
 * Emits a short beep associated to @surface.
 *
 * If the display of @surface does not support per-surface beeps,
 * emits a short beep on the display just as [method@Sit.Display.beep].
 */
void
sit_surface_beep (SitSurface *surface)
{
  g_return_if_fail (SIT_IS_SURFACE (surface));

  if (SIT_SURFACE_DESTROYED (surface))
    return;

  if (SIT_SURFACE_GET_CLASS (surface)->beep (surface))
    return;

  sit_display_beep (surface->display);
}

void
_sit_display_set_surface_under_pointer (SitDisplay *display,
                                        SitDevice  *device,
                                        SitSurface  *surface)
{
  SitPointerSurfaceInfo *device_info;

  device_info = _sit_display_get_pointer_info (display, device);

  if (device_info->surface_under_pointer)
    g_object_unref (device_info->surface_under_pointer);
  device_info->surface_under_pointer = surface;

  if (surface)
    {
      g_object_ref (surface);
      update_cursor (display, device);
    }
}

#define SIT_ANY_BUTTON_MASK (SIT_BUTTON1_MASK | \
                             SIT_BUTTON2_MASK | \
                             SIT_BUTTON3_MASK | \
                             SIT_BUTTON4_MASK | \
                             SIT_BUTTON5_MASK)

void
_sit_windowing_got_event (SitDisplay *display,
                          GList      *event_link,
                          SitEvent   *event,
                          gulong      serial)
{
  SitSurface *event_surface = NULL;
  gboolean unlink_event = FALSE;
  SitDisplayDeviceGrabInfo *button_release_grab;
  SitPointerSurfaceInfo *pointer_info = NULL;
  SitDevice *device;
  SitEventType type;
  guint32 timestamp;

  _sit_display_update_last_event (display, event);

  device = sit_event_get_device (event);
  timestamp = sit_event_get_time (event);

  if (device)
    {
      if (timestamp != SIT_CURRENT_TIME)
        sit_device_set_timestamp (device, timestamp);

      if (sit_device_get_source (device) != SIT_SOURCE_KEYBOARD &&
          sit_device_get_source (device) != SIT_SOURCE_TABLET_PAD)
        {
          pointer_info = _sit_display_get_pointer_info (display, device);
          pointer_info->last_physical_device = device;
        }

      _sit_display_device_grab_update (display, device, serial);
    }

  event_surface = sit_event_get_surface (event);
  if (!event_surface)
    goto out;

  type = sit_event_get_event_type (event);
  if (type == SIT_ENTER_NOTIFY)
    _sit_display_set_surface_under_pointer (display, device, event_surface);
  else if (type == SIT_LEAVE_NOTIFY)
    _sit_display_set_surface_under_pointer (display, device, NULL);

  if (type == SIT_BUTTON_PRESS)
    {
      SitSurface *grab_surface;
      gboolean owner_events;

      if (!sit_device_grab_info (display, device, &grab_surface, &owner_events))
        {
          _sit_display_add_device_grab (display,
                                        device,
                                        event_surface,
                                        FALSE,
                                        SIT_ALL_EVENTS_MASK,
                                        serial,
                                        sit_event_get_time (event),
                                        TRUE);
          _sit_display_device_grab_update (display, device, serial);
        }
    }
  else if (type == SIT_BUTTON_RELEASE ||
           type == SIT_TOUCH_CANCEL ||
           type == SIT_TOUCH_END)
    {
      if (type == SIT_BUTTON_RELEASE ||
          sit_event_get_pointer_emulated (event))
        {
          button_release_grab =
            _sit_display_has_device_grab (display, device, serial);

          if (button_release_grab &&
              button_release_grab->implicit &&
              (sit_event_get_modifier_state (event) & SIT_ANY_BUTTON_MASK & ~(SIT_BUTTON1_MASK << (sit_button_event_get_button (event) - 1))) == 0)
            {
              button_release_grab->serial_end = serial;
              button_release_grab->implicit_ungrab = FALSE;
              _sit_display_device_grab_update (display, device, serial);
            }
        }
    }

 out:
  if (unlink_event)
    {
      _sit_event_queue_remove_link (display, event_link);
      g_list_free_1 (event_link);
      sit_event_unref (event);
    }

  /* This does two things - first it sees if there are motions at the
   * end of the queue that can be compressed. Second, if there is just
   * a single motion that won't be dispatched because it is a compression
   * candidate it queues up flushing the event queue.
   */
  _sit_event_queue_handle_motion_compression (display);
  sit_event_queue_handle_scroll_compression (display);

  if (event_surface)
    {
      SitFrameClock *clock = sit_surface_get_frame_clock (event_surface);

      if (clock) /* might be NULL if surface was destroyed */
        sit_frame_clock_request_phase (clock, SIT_FRAME_CLOCK_PHASE_FLUSH_EVENTS);
    }
}

/**
 * sit_surface_create_similar_surface:
 * @surface: surface to make new surface similar to
 * @content: the content for the new surface
 * @width: width of the new surface
 * @height: height of the new surface
 *
 * Create a new Cairo surface that is as compatible as possible with the
 * given @surface.
 *
 * For example the new surface will have the same fallback resolution
 * and font options as @surface. Generally, the new surface will also
 * use the same backend as @surface, unless that is not possible for
 * some reason. The type of the returned surface may be examined with
 * cairo_surface_get_type().
 *
 * Initially the surface contents are all 0 (transparent if contents
 * have transparency, black otherwise.)
 *
 * This function always returns a valid pointer, but it will return a
 * pointer to a “nil” surface if @other is already in an error state
 * or any other error occurs.
 *
 * Returns: a pointer to the newly allocated surface. The caller
 *   owns the surface and should call cairo_surface_destroy() when done
 *   with it.
 *
 * Deprecated: 4.12: Create a suitable cairo image surface yourself
 */
cairo_surface_t *
sit_surface_create_similar_surface (SitSurface      *surface,
                                    cairo_content_t  content,
                                    int              width,
                                    int              height)
{
  cairo_surface_t *similar_surface;
  int scale;

  g_return_val_if_fail (SIT_IS_SURFACE (surface), NULL);

  scale = sit_surface_get_scale_factor (surface);

  similar_surface = cairo_image_surface_create (sit_cairo_format_for_content (content),
                                                width * scale, height * scale);
  cairo_surface_set_device_scale (similar_surface, scale, scale);

  return similar_surface;
}

/* This function is called when the XWindow is really gone.
 */
void
sit_surface_destroy_notify (SitSurface *surface)
{
  SIT_SURFACE_GET_CLASS (surface)->destroy_notify (surface);
}

/**
 * sit_drag_operation_begin:
 * @surface: the source surface for this drag
 * @device: the device that controls this drag
 * @content: (transfer none): the offered content
 * @actions: the actions supported by this drag
 * @dx: the x offset to @device's position where the drag nominally started
 * @dy: the y offset to @device's position where the drag nominally started
 *
 * Starts a drag and creates a new drag context for it.
 *
 * This function is called by the drag source. After this call, you
 * probably want to set up the drag icon using the surface returned
 * by [method@Sit.Drag.get_drag_surface].
 *
 * This function returns a reference to the [class@Sit.Drag] object,
 * but SIT keeps its own reference as well, as long as the DND operation
 * is going on.
 *
 * Note: if @actions include %SIT_ACTION_MOVE, you need to listen for
 * the [signal@Sit.Drag::dnd-finished] signal and delete the data at
 * the source if [method@Sit.Drag.get_selected_action] returns
 * %SIT_ACTION_MOVE.
 *
 * Returns: (transfer full) (nullable): a newly created `SitDragOperation`
 */
SitDragOperation *
sit_drag_operation_begin (SitSurface          *surface,
                SitDevice          *device,
                SitContentProvider *content,
                SitDragAction       actions,
                double              dx,
                double              dy)
{
  g_return_val_if_fail (SIT_IS_SURFACE (surface), NULL);
  g_return_val_if_fail (SIT_IS_DEVICE (device), NULL);
  g_return_val_if_fail (surface->display == sit_device_get_display (device), NULL);
  g_return_val_if_fail (SIT_IS_CONTENT_PROVIDER (content), NULL);

  return SIT_SURFACE_GET_CLASS (surface)->drag_begin (surface, device, content, actions, dx, dy);
}

static void
sit_surface_ensure_motion (SitSurface *surface)
{
  SitDisplay *display;
  SitSeat *seat;
  SitDevice *device;
  SitEvent *event;
  double x, y;
  SitModifierType state;
  SitSurface *grab_surface;

  if (!surface->request_motion)
    return;

  surface->request_motion = FALSE;

  display = sit_surface_get_display (surface);
  seat = sit_display_get_default_seat (display);
  if (!seat)
    return;

  device = sit_seat_get_pointer (seat);

  if (!sit_surface_get_device_position (surface, device, &x, &y, &state))
    return;

  if (sit_device_grab_info (display, device, &grab_surface, NULL))
    {
      if (grab_surface != surface)
        return;
    }

  event = sit_motion_event_new (surface,
                                device,
                                NULL,
                                SIT_CURRENT_TIME,
                                state,
                                x, y,
                                NULL);

  sit_surface_handle_event (event);
  sit_event_unref (event);
}

static void
sit_surface_flush_events (SitFrameClock *clock,
                          void          *data)
{
  SitSurface *surface = SIT_SURFACE (data);

  _sit_event_queue_flush (surface->display);
  sit_surface_ensure_motion (surface);
  _sit_display_pause_events (surface->display);

  sit_frame_clock_request_phase (clock, SIT_FRAME_CLOCK_PHASE_RESUME_EVENTS);
  surface->frame_clock_events_paused = TRUE;
}

static void
sit_surface_resume_events (SitFrameClock *clock,
                           void          *data)
{
  SitSurface *surface = SIT_SURFACE (data);

  if (surface->frame_clock_events_paused)
    {
      _sit_display_unpause_events (surface->display);
      surface->frame_clock_events_paused = FALSE;
    }
}

void
sit_surface_set_frame_clock (SitSurface     *surface,
                             SitFrameClock *clock)
{
  g_return_if_fail (SIT_IS_SURFACE (surface));
  g_return_if_fail (clock == NULL || SIT_IS_FRAME_CLOCK (clock));

  if (clock == surface->frame_clock)
    return;

  if (clock)
    {
      g_object_ref (clock);

      g_signal_connect (G_OBJECT (clock),
                        "flush-events",
                        G_CALLBACK (sit_surface_flush_events),
                        surface);
      g_signal_connect (G_OBJECT (clock),
                        "resume-events",
                        G_CALLBACK (sit_surface_resume_events),
                        surface);
      g_signal_connect (G_OBJECT (clock),
                        "layout",
                        G_CALLBACK (sit_surface_layout_on_clock),
                        surface);
      g_signal_connect (G_OBJECT (clock),
                        "paint",
                        G_CALLBACK (sit_surface_paint_on_clock),
                        surface);

      if (surface->update_freeze_count == 0)
        _sit_frame_clock_inhibit_freeze (clock);
    }

  if (surface->frame_clock)
    {
      if (surface->frame_clock_events_paused)
        sit_surface_resume_events (surface->frame_clock, G_OBJECT (surface));

      g_signal_handlers_disconnect_by_func (G_OBJECT (surface->frame_clock),
                                            G_CALLBACK (sit_surface_flush_events),
                                            surface);
      g_signal_handlers_disconnect_by_func (G_OBJECT (surface->frame_clock),
                                            G_CALLBACK (sit_surface_resume_events),
                                            surface);
      g_signal_handlers_disconnect_by_func (G_OBJECT (surface->frame_clock),
                                            G_CALLBACK (sit_surface_layout_on_clock),
                                            surface);
      g_signal_handlers_disconnect_by_func (G_OBJECT (surface->frame_clock),
                                            G_CALLBACK (sit_surface_paint_on_clock),
                                            surface);

      if (surface->update_freeze_count == 0)
        _sit_frame_clock_uninhibit_freeze (surface->frame_clock);

      g_object_unref (surface->frame_clock);
    }

  surface->frame_clock = clock;
}

/**
 * sit_surface_get_frame_clock:
 * @surface: surface to get frame clock for
 *
 * Gets the frame clock for the surface.
 *
 * The frame clock for a surface never changes unless the surface is
 * reparented to a new toplevel surface.
 *
 * Returns: (transfer none): the frame clock
 */
SitFrameClock *
sit_surface_get_frame_clock (SitSurface *surface)
{
  g_return_val_if_fail (SIT_IS_SURFACE (surface), NULL);

  return surface->frame_clock;
}

/**
 * sit_surface_get_scale_factor:
 * @surface: surface to get scale factor for
 *
 * Returns the internal scale factor that maps from surface coordinates
 * to the actual device pixels.
 *
 * On traditional systems this is 1, but on very high density outputs
 * this can be a higher value (often 2). A higher value means that drawing
 * is automatically scaled up to a higher resolution, so any code doing
 * drawing will automatically look nicer. However, if you are supplying
 * pixel-based data the scale value can be used to determine whether to
 * use a pixel resource with higher resolution data.
 *
 * The scale factor may change during the lifetime of the surface.
 *
 * Returns: the scale factor
 */
int
sit_surface_get_scale_factor (SitSurface *surface)
{
  g_return_val_if_fail (SIT_IS_SURFACE (surface), 1);

  return (int) ceil (sit_surface_get_scale (surface));
}

/**
 * sit_surface_get_scale:
 * @surface: surface to get scale for
 *
 * Returns the internal scale that maps from surface coordinates
 * to the actual device pixels.
 *
 * When the scale is bigger than 1, the windowing system prefers to get
 * buffers with a resolution that is bigger than the surface size (e.g.
 * to show the surface on a high-resolution display, or in a magnifier).
 *
 * Compare with [method@Sit.Surface.get_scale_factor], which returns the
 * next larger integer.
 *
 * The scale may change during the lifetime of the surface.
 *
 * Returns: the scale
 *
 * Since: 4.12
 */
double
sit_surface_get_scale (SitSurface *surface)
{
  g_return_val_if_fail (SIT_IS_SURFACE (surface), 1.);

  if (SIT_SURFACE_DESTROYED (surface))
    return 1.;

  return SIT_SURFACE_GET_CLASS (surface)->get_scale (surface);
}

static void
sit_surface_update_opaque_region (SitSurface *self)
{
  SitSurfacePrivate *priv = sit_surface_get_instance_private (self);
  cairo_region_t *region;

  if (priv->opaque_region == NULL)
    {
      if (priv->opaque_rect.width <= 0)
        region = NULL;
      else
        region = cairo_region_create_rectangle (&priv->opaque_rect);
    }
  else
    {
      if (priv->opaque_rect.width <= 0)
        region = cairo_region_reference (priv->opaque_region);
      else
        {
          region = cairo_region_copy (priv->opaque_region);
          cairo_region_union_rectangle (region, &priv->opaque_rect);
        }
    }

  SIT_SURFACE_GET_CLASS (self)->set_opaque_region (self, region);

  g_clear_pointer (&region, cairo_region_destroy);
}

/**
 * sit_surface_set_opaque_region:
 * @surface: a top-level `SitSurface`
 * @region: (nullable): a region, or %NULL to make the entire
 *   surface opaque
 *
 * Marks a region of the `SitSurface` as opaque.
 *
 * For optimisation purposes, compositing window managers may
 * like to not draw obscured regions of surfaces, or turn off blending
 * during for these regions. With RGB windows with no transparency,
 * this is just the shape of the window, but with ARGB32 windows, the
 * compositor does not know what regions of the window are transparent
 * or not.
 *
 * This function only works for toplevel surfaces.
 *
 * SIT will update this property automatically if the @surface background
 * is opaque, as we know where the opaque regions are. If your surface
 * background is not opaque, please update this property in your
 * [SitWidgetClass.css_changed](../sit/vfunc.Widget.css_changed.html) handler.
 *
 * Deprecated: 4.16: SIT can figure out the opaque parts of a window itself
 *   by inspecting the contents that are drawn.
 */
void
sit_surface_set_opaque_region (SitSurface      *surface,
                               cairo_region_t *region)
{
  SitSurfacePrivate *priv = sit_surface_get_instance_private (surface);

  g_return_if_fail (SIT_IS_SURFACE (surface));
  g_return_if_fail (!SIT_SURFACE_DESTROYED (surface));

  if (cairo_region_equal (priv->opaque_region, region))
    return;

  g_clear_pointer (&priv->opaque_region, cairo_region_destroy);

  if (region != NULL)
    priv->opaque_region = cairo_region_reference (region);

  sit_surface_update_opaque_region (surface);
}

/* Sets the opaque rect from the rendernode via end_frame() */
void
sit_surface_set_opaque_rect (SitSurface            *self,
                             const graphene_rect_t *rect)
{
  SitSurfacePrivate *priv = sit_surface_get_instance_private (self);
  cairo_rectangle_int_t opaque;

  if (rect == NULL || !sit_rect_to_cairo_shrink (rect, &opaque))
    opaque = (cairo_rectangle_int_t) { 0, 0, 0, 0 };

  if (sit_rectangle_equal (&priv->opaque_rect, &opaque))
    return;

  priv->opaque_rect = opaque;

  sit_surface_update_opaque_region (self);
}

/*
 * sit_surface_is_opaque:
 * @self: a surface
 *
 * Checks if the whole surface is known to be opaque.
 * This allows using an RGBx buffer instead of RGBA.
 *
 * This function works for the currently rendered frame inside
 * begin_frame() implementations.
 *
 * Returns: %TRUE if the whole surface is provably opaque
 **/
gboolean
sit_surface_is_opaque (SitSurface *self)
{
  SitSurfacePrivate *priv = sit_surface_get_instance_private (self);
  cairo_rectangle_int_t whole = { 0, 0, self->width, self->height };

  if (sit_rectangle_contains (&priv->opaque_rect, &whole))
    return TRUE;

  if (priv->opaque_region &&
      cairo_region_contains_rectangle (priv->opaque_region, &whole) == CAIRO_REGION_OVERLAP_IN)
    return TRUE;

  return FALSE;
}

void
sit_surface_set_state (SitSurface      *surface,
                       SitToplevelState new_state)
{
  gboolean was_sticky, sticky;
  g_return_if_fail (SIT_IS_SURFACE (surface));

  if (new_state == surface->state)
    return; /* No actual work to do, nothing changed. */

  /* Actually update the field in SitSurface, this is sort of an odd
   * place to do it, but seems like the safest since it ensures we expose no
   * inconsistent state to the user.
   */

  was_sticky = SIT_SURFACE_IS_STICKY (surface);

  surface->state = new_state;

  sticky = SIT_SURFACE_IS_STICKY (surface);

  if (SIT_IS_TOPLEVEL (surface))
    g_object_notify (G_OBJECT (surface), "state");

  if (was_sticky != sticky)
    g_object_notify (G_OBJECT (surface), "sticky");
}

void
sit_synthesize_surface_state (SitSurface       *surface,
                              SitToplevelState  unset_flags,
                              SitToplevelState  set_flags)
{
  sit_surface_set_state (surface, (surface->state | set_flags) & ~unset_flags);
}

void
sit_surface_queue_state_change (SitSurface       *surface,
                                SitToplevelState  unset_flags,
                                SitToplevelState  set_flags)
{
  SitFrameClock *frame_clock;

  surface->pending_unset_flags |= unset_flags;
  surface->pending_set_flags &= ~unset_flags;

  surface->pending_set_flags |= set_flags;
  surface->pending_unset_flags &= ~set_flags;

  frame_clock = sit_surface_get_frame_clock (surface);
  if (!frame_clock || sit_frame_clock_is_frozen (frame_clock))
    sit_surface_apply_state_change (surface);
}

void
sit_surface_apply_state_change (SitSurface *surface)
{
  if (!surface->pending_unset_flags && !surface->pending_set_flags)
    return;

  sit_synthesize_surface_state (surface,
                                surface->pending_unset_flags,
                                surface->pending_set_flags);
  surface->pending_unset_flags = 0;
  surface->pending_set_flags = 0;
}

static gboolean
set_is_mapped_idle (gpointer user_data)
{
  SitSurface *surface = SIT_SURFACE (user_data);

  surface->set_is_mapped_source_id = 0;

  g_return_val_if_fail (surface->pending_is_mapped != surface->is_mapped,
                        G_SOURCE_REMOVE);

  surface->is_mapped = surface->pending_is_mapped;
  if (surface->is_mapped)
    sit_surface_invalidate_rect (surface, NULL);

  g_object_notify (G_OBJECT (surface), "mapped");

  return G_SOURCE_REMOVE;
}

void
sit_surface_set_is_mapped (SitSurface *surface,
                           gboolean    is_mapped)
{
  gboolean was_mapped;

  if (surface->pending_is_mapped != surface->is_mapped)
    g_clear_handle_id (&surface->set_is_mapped_source_id, g_source_remove);

  surface->pending_is_mapped = is_mapped;

  was_mapped = surface->is_mapped;
  surface->is_mapped = is_mapped;
  if (surface->is_mapped)
    sit_surface_invalidate_rect (surface, NULL);

  if (was_mapped != is_mapped)
    g_object_notify (G_OBJECT (surface), "mapped");
}

static void
sit_surface_queue_set_is_mapped (SitSurface *surface,
                                 gboolean    is_mapped)
{
  if (surface->pending_is_mapped == is_mapped)
    return;

  surface->pending_is_mapped = is_mapped;

  if (surface->is_mapped == surface->pending_is_mapped)
    {
      g_clear_handle_id (&surface->set_is_mapped_source_id, g_source_remove);
    }
  else
    {
      g_return_if_fail (!surface->set_is_mapped_source_id);

      surface->set_is_mapped_source_id =
        g_idle_add_full (G_PRIORITY_HIGH - 10, set_is_mapped_idle, surface, NULL);
      sit_source_set_static_name_by_id (surface->set_is_mapped_source_id, "[sit] set_is_mapped_idle");
    }
}

static gboolean
check_autohide (SitEvent *event)
{
  SitDisplay *display;
  SitDevice *device;
  SitSurface *grab_surface, *event_surface;
  SitEventType evtype = sit_event_get_event_type (event);

 switch ((guint) evtype)
    {
    case SIT_BUTTON_PRESS:
#if 0
    // FIXME: we need to ignore the release that is paired
    // with the press starting the grab - due to implicit
    // grabs, it will be delivered to the same place as the
    // press, and will cause the auto dismissal to be triggered.
    case SIT_BUTTON_RELEASE:
    case SIT_TOUCH_END:
    case SIT_TOUCH_CANCEL:
#endif
    case SIT_TOUCH_BEGIN:
    case SIT_TOUCHPAD_SWIPE:
    case SIT_TOUCHPAD_PINCH:
      display = sit_event_get_display (event);
      device = sit_event_get_device (event);
      if (sit_device_grab_info (display, device, &grab_surface, NULL))
        {
          event_surface = sit_event_get_surface (event);
          if (event_surface->autohide &&
              evtype != SIT_TOUCH_BEGIN &&
              !event_surface->has_pointer)
            event_surface = NULL;

          if (grab_surface->autohide &&
              (!event_surface ||
               (grab_surface != event_surface &&
                grab_surface != event_surface->parent)))
            {
              SitSurface *surface = grab_surface;

              do
                {
                  sit_surface_hide (surface);
                  surface = surface->parent;
                }
              while (surface->autohide && surface != event_surface);

              return TRUE;
            }
        }
      break;
    case SIT_ENTER_NOTIFY:
    case SIT_LEAVE_NOTIFY:
      event_surface = sit_event_get_surface (event);
      if (event_surface->autohide &&
          sit_crossing_event_get_mode (event) == SIT_CROSSING_NORMAL)
        event_surface->has_pointer = evtype == SIT_ENTER_NOTIFY;
      break;
    default:;
    }

  return FALSE;
}

static inline void
add_event_mark (SitEvent *event,
                gint64    time,
                gint64    end_time)
{
#ifdef HAVE_SYSPROF
  char *message = NULL;
  const char *kind;
  GEnumClass *class;
  GEnumValue *value;
  SitEventType event_type;

  event_type = sit_event_get_event_type (event);
  class = g_type_class_ref (SIT_TYPE_EVENT_TYPE);
  value = g_enum_get_value (class, event_type);
  g_type_class_unref (class);
  kind = value ? value->value_nick : "Event";

  switch ((int) event_type)
    {
    case SIT_MOTION_NOTIFY:
      {
        double x, y;
        sit_event_get_position (event, &x, &y);
        message = g_strdup_printf ("%s {x=%lf, y=%lf, state=0x%x}",
                                   kind,
                                   x, y,
                                   sit_event_get_modifier_state (event));
        break;
      }

    case SIT_BUTTON_PRESS:
    case SIT_BUTTON_RELEASE:
      {
        double x, y;
        sit_event_get_position (event, &x, &y);
        message = g_strdup_printf ("%s {button=%u, x=%lf, y=%lf, state=0x%x}",
                                   kind,
                                   sit_button_event_get_button (event),
                                   x, y,
                                   sit_event_get_modifier_state (event));
        break;
      }

    case SIT_KEY_PRESS:
    case SIT_KEY_RELEASE:
      {
        message = g_strdup_printf ("%s {keyval=%u, state=0x%x, keycode=%u layout=%u level=%u is_modifier=%u}",
                                   kind,
                                   sit_key_event_get_keyval (event),
                                   sit_event_get_modifier_state (event),
                                   sit_key_event_get_keycode (event),
                                   sit_key_event_get_layout (event),
                                   sit_key_event_get_level (event),
                                   sit_key_event_is_modifier (event));
        break;
      }

    case SIT_ENTER_NOTIFY:
    case SIT_LEAVE_NOTIFY:
    case SIT_TOUCHPAD_SWIPE:
    case SIT_TOUCHPAD_PINCH:
    case SIT_SCROLL:
    case SIT_DRAG_ENTER:
    case SIT_DRAG_LEAVE:
    case SIT_DRAG_MOTION:
    case SIT_DROP_START:
    case SIT_TOUCH_BEGIN:
    case SIT_TOUCH_UPDATE:
    case SIT_TOUCH_END:
    case SIT_TOUCH_CANCEL:
    case SIT_PAD_BUTTON_PRESS:
    case SIT_PAD_BUTTON_RELEASE:
    case SIT_PAD_RING:
    case SIT_PAD_STRIP:
    case SIT_PAD_DIAL:
    case SIT_PAD_GROUP_MODE:
    case SIT_GRAB_BROKEN:
    case SIT_DELETE:
    case SIT_FOCUS_CHANGE:
    case SIT_PROXIMITY_IN:
    case SIT_PROXIMITY_OUT:
    case SIT_EVENT_LAST:
    default:
      break;
    }

  sit_profiler_add_mark (time, end_time - time, "Event", message ? message : kind);

  g_free (message);
#endif
}

gboolean
sit_surface_handle_event (SitEvent *event)
{
  SitSurface *surface = sit_event_get_surface (event);
  gint64 begin_time = SIT_PROFILER_CURRENT_TIME;
  gboolean handled = FALSE;

  if (!SIT_SURFACE_IS_MAPPED (surface))
    return FALSE;

  if (check_autohide (event))
    return TRUE;


  if (sit_event_get_event_type (event) == SIT_MOTION_NOTIFY)
    surface->request_motion = FALSE;

  g_signal_emit (surface, signals[EVENT], 0, event, &handled);

  if (SIT_PROFILER_IS_RUNNING)
    add_event_mark (event, begin_time, SIT_PROFILER_CURRENT_TIME);

  return handled;
}

/*
 * sit_surface_request_motion:
 * @surface: a `SitSurface`
 *
 * Request that the next frame cycle should deliver a motion
 * event for @surface.
 *
 * The motion event will be delivered if the pointer is over the
 * surface, regardless whether the pointer has moved or not. This
 * is used by SIT after moving widgets around.
 */
void
sit_surface_request_motion (SitSurface *surface)
{
  surface->request_motion = TRUE;
}

/**
 * sit_surface_translate_coordinates:
 * @from: the origin surface
 * @to: the target surface
 * @x: (inout): coordinates to translate
 * @y: (inout): coordinates to translate
 *
 * Translates coordinates between two surfaces.
 *
 * Note that this only works if @to and @from are popups or
 * transient-for to the same toplevel (directly or indirectly).
 *
 * Returns: %TRUE if the coordinates were successfully translated
 */
gboolean
sit_surface_translate_coordinates (SitSurface *from,
                                   SitSurface *to,
                                   double     *x,
                                   double     *y)
{
  double in_x, in_y, out_x, out_y;
  int x1, y1, x2, y2;
  SitSurface *f, *t;

  g_return_val_if_fail (SIT_IS_SURFACE (from), FALSE);
  g_return_val_if_fail (SIT_IS_SURFACE (to), FALSE);
  g_return_val_if_fail (x != NULL, FALSE);
  g_return_val_if_fail (y != NULL, FALSE);

  in_x = *x;
  in_y = *y;

  x1 = 0;
  y1 = 0;
  f = from;
  while (f->parent)
    {
      x1 += f->x;
      y1 += f->y;
      f = f->parent;
    }

  x2 = 0;
  y2 = 0;
  t = to;
  while (t->parent)
    {
      x2 += t->x;
      y2 += t->y;
      t = t->parent;
    }

  if (f != t)
    return FALSE;

  out_x = in_x + (x1 - x2);
  out_y = in_y + (y1 - y2);

  *x = out_x;
  *y = out_y;

  return TRUE;
}

SitSeat *
sit_surface_get_seat_from_event (SitSurface *surface,
                                 SitEvent   *event)
{
  if (event)
    {
      SitSeat *seat = NULL;

      seat = sit_event_get_seat (event);

      if (seat)
        return seat;
    }
  return sit_display_get_default_seat (surface->display);
}

void
sit_surface_enter_monitor (SitSurface *surface,
                           SitMonitor *monitor)
{
  g_signal_emit (surface, signals[ENTER_MONITOR], 0, monitor);
}

void
sit_surface_leave_monitor (SitSurface *surface,
                           SitMonitor *monitor)
{
  g_signal_emit (surface, signals[LEAVE_MONITOR], 0, monitor);
}

SitSubsurface *
sit_surface_create_subsurface (SitSurface *surface)
{
  SitSubsurface *subsurface;

  subsurface = SIT_SURFACE_GET_CLASS (surface)->create_subsurface (surface);

  if (subsurface)
    {
      subsurface->parent = g_object_ref (surface);
      g_ptr_array_add (surface->subsurfaces, subsurface);
    }

  return subsurface;
}

gsize
sit_surface_get_n_subsurfaces (SitSurface *surface)
{
  return surface->subsurfaces->len;
}

SitSubsurface *
sit_surface_get_subsurface (SitSurface *surface,
                            gsize       idx)
{
  return g_ptr_array_index (surface->subsurfaces, idx);
}

SitColorState *
sit_surface_get_color_state (SitSurface *surface)
{
  SitSurfacePrivate *priv = sit_surface_get_instance_private (surface);

  return priv->color_state;
}

void
sit_surface_set_color_state (SitSurface    *surface,
                             SitColorState *color_state)
{
  SitSurfacePrivate *priv = sit_surface_get_instance_private (surface);

  if (sit_color_state_equal (priv->color_state, color_state))
    return;

  sit_color_state_unref (priv->color_state);
  priv->color_state = sit_color_state_ref (color_state);

  sit_surface_invalidate_rect (surface, NULL);
}

/*<private>
 * sit_surface_set_attached_context:
 * @self: the surface
 * @context: (nullable): the context to attach
 *
 * This function is an implementation detail for SitDrawContext.
 *
 * Use draw context functions like sit_draw_context_attach() or
 * sit_draw_context_detach().
 **/
void
sit_surface_set_attached_context (SitSurface     *self,
                                  SitDrawContext *context)
{
  SitSurfacePrivate *priv = sit_surface_get_instance_private (self);
  
  priv->attached_context = context;
}

SitDrawContext *
sit_surface_get_attached_context (SitSurface *self)
{
  SitSurfacePrivate *priv = sit_surface_get_instance_private (self);

  return priv->attached_context;
}
