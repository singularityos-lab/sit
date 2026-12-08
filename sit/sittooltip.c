/* sittooltip.c
 *
 * Copyright (C) 2006-2007 Imendio AB
 * Contact: Kristian Rietveld <kris@imendio.com>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#include "config.h"

#include "sittooltip.h"
#include "sittooltipprivate.h"

#include <math.h>
#include <string.h>

#include "sitwindow.h"
#include "sitmain.h"
#include "sitsettings.h"
#include "sitsizerequest.h"
#include "sittooltipwindowprivate.h"
#include "sitwindowprivate.h"
#include "sitwidgetprivate.h"
#include "sitnative.h"
#include "sitprivate.h"

/**
 * SitTooltip:
 *
 * Represents a widget tooltip.
 *
 * Basic tooltips can be realized simply by using
 * [method@Sit.Widget.set_tooltip_text] or
 * [method@Sit.Widget.set_tooltip_markup] without
 * any explicit tooltip object.
 *
 * When you need a tooltip with a little more fancy contents,
 * like adding an image, or you want the tooltip to have different
 * contents per `SitTreeView` row or cell, you will have to do a
 * little more work:
 *
 * - Set the [property@Sit.Widget:has-tooltip] property to %TRUE.
 *   This will make SIT monitor the widget for motion and related events
 *   which are needed to determine when and where to show a tooltip.
 *
 * - Connect to the [signal@Sit.Widget::query-tooltip] signal.
 *   This signal will be emitted when a tooltip is supposed to be shown.
 *   One of the arguments passed to the signal handler is a `SitTooltip`
 *   object. This is the object that we are about to display as a tooltip,
 *   and can be manipulated in your callback using functions like
 *   [method@Sit.Tooltip.set_icon]. There are functions for setting
 *   the tooltip’s markup, setting an image from a named icon, or even
 *   putting in a custom widget.
 *
 * - Return %TRUE from your ::query-tooltip handler. This causes the tooltip
 *   to be show. If you return %FALSE, it will not be shown.
 */


#define HOVER_TIMEOUT          500
#define BROWSE_TIMEOUT         60
#define BROWSE_DISABLE_TIMEOUT 500

#define SIT_TOOLTIP_CLASS(klass)         (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_TOOLTIP, SitTooltipClass))
#define SIT_IS_TOOLTIP_CLASS(klass)      (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_TOOLTIP))
#define SIT_TOOLTIP_GET_CLASS(obj)       (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_TOOLTIP, SitTooltipClass))

/* We keep a single SitTooltip object per display. The tooltip object
 * owns a SitTooltipWindow widget, which is using a popup surface, similar
 * to what a SitPopover does. It gets reparented to the right native widget
 * whenever a tooltip is to be shown. The tooltip object keeps a weak
 * ref on the native in order to remove the tooltip window when the
 * native goes away.
 */
typedef struct _SitTooltipClass   SitTooltipClass;

struct _SitTooltip
{
  GObject parent_instance;

  SitWidget *window;

  SitWidget *tooltip_widget;

  SitWidget *native;

  guint timeout_id;
  guint browse_mode_timeout_id;

  SitRectangle tip_area;

  guint browse_mode_enabled : 1;
  guint tip_area_set : 1;
  guint custom_was_reset : 1;
};

struct _SitTooltipClass
{
  GObjectClass parent_class;
};

#define SIT_TOOLTIP_VISIBLE(tooltip) ((tooltip)->window && sit_widget_get_visible (SIT_WIDGET((tooltip)->window)))

static void       sit_tooltip_dispose              (GObject         *object);

static void       sit_tooltip_window_hide          (SitWidget       *widget,
						    gpointer         user_data);
static void       sit_tooltip_display_closed       (SitDisplay      *display,
						    gboolean         was_error,
						    SitTooltip      *tooltip);
static void       sit_tooltip_set_surface          (SitTooltip      *tooltip,
						    SitSurface       *surface);

static void       sit_tooltip_handle_event_internal (SitEventType   event_type,
                                                     SitSurface    *surface,
                                                     SitWidget     *target_widget,
                                                     double        dx,
                                                     double        dy);

static GQuark quark_current_tooltip;

G_DEFINE_TYPE (SitTooltip, sit_tooltip, G_TYPE_OBJECT);

static void
sit_tooltip_class_init (SitTooltipClass *klass)
{
  GObjectClass *object_class;

  quark_current_tooltip = g_quark_from_static_string ("sit-display-current-tooltip");

  object_class = G_OBJECT_CLASS (klass);

  object_class->dispose = sit_tooltip_dispose;
}

static void
sit_tooltip_init (SitTooltip *tooltip)
{
  tooltip->timeout_id = 0;
  tooltip->browse_mode_timeout_id = 0;

  tooltip->browse_mode_enabled = FALSE;

  tooltip->tooltip_widget = NULL;

  tooltip->native = NULL;

  tooltip->window = sit_tooltip_window_new ();
  g_object_ref_sink (tooltip->window);
  g_signal_connect (tooltip->window, "hide",
                    G_CALLBACK (sit_tooltip_window_hide),
                    tooltip);
}

static void
sit_tooltip_dispose (GObject *object)
{
  SitTooltip *tooltip = SIT_TOOLTIP (object);

  if (tooltip->timeout_id)
    {
      g_source_remove (tooltip->timeout_id);
      tooltip->timeout_id = 0;
    }

  if (tooltip->browse_mode_timeout_id)
    {
      g_source_remove (tooltip->browse_mode_timeout_id);
      tooltip->browse_mode_timeout_id = 0;
    }

  sit_tooltip_set_custom (tooltip, NULL);
  sit_tooltip_set_surface (tooltip, NULL);

  if (tooltip->window)
    {
      SitDisplay *display;

      display = sit_widget_get_display (tooltip->window);
      g_signal_handlers_disconnect_by_func (display,
					    sit_tooltip_display_closed,
					    tooltip);
      sit_tooltip_window_set_relative_to (SIT_TOOLTIP_WINDOW (tooltip->window), NULL);
      g_clear_object (&tooltip->window);
    }

  G_OBJECT_CLASS (sit_tooltip_parent_class)->dispose (object);
}

/* public API */

/**
 * sit_tooltip_set_markup:
 * @tooltip: a `SitTooltip`
 * @markup: (nullable): a string with Pango markup or %NLL
 *
 * Sets the text of the tooltip to be @markup.
 *
 * The string must be marked up with Pango markup.
 * If @markup is %NULL, the label will be hidden.
 */
void
sit_tooltip_set_markup (SitTooltip  *tooltip,
			const char *markup)
{
  g_return_if_fail (SIT_IS_TOOLTIP (tooltip));

  sit_tooltip_window_set_label_markup (SIT_TOOLTIP_WINDOW (tooltip->window), markup);
}

/**
 * sit_tooltip_set_text:
 * @tooltip: a `SitTooltip`
 * @text: (nullable): a text string
 *
 * Sets the text of the tooltip to be @text.
 *
 * If @text is %NULL, the label will be hidden.
 * See also [method@Sit.Tooltip.set_markup].
 */
void
sit_tooltip_set_text (SitTooltip  *tooltip,
                      const char *text)
{
  g_return_if_fail (SIT_IS_TOOLTIP (tooltip));

  sit_tooltip_window_set_label_text (SIT_TOOLTIP_WINDOW (tooltip->window), text);
}

/**
 * sit_tooltip_set_icon:
 * @tooltip: a `SitTooltip`
 * @paintable: (nullable): a `SitPaintable`
 *
 * Sets the icon of the tooltip (which is in front of the text) to be
 * @paintable.  If @paintable is %NULL, the image will be hidden.
 */
void
sit_tooltip_set_icon (SitTooltip   *tooltip,
		      SitPaintable *paintable)
{
  g_return_if_fail (SIT_IS_TOOLTIP (tooltip));
  g_return_if_fail (paintable == NULL || SIT_IS_PAINTABLE (paintable));

  sit_tooltip_window_set_image_icon (SIT_TOOLTIP_WINDOW (tooltip->window), paintable);
}

/**
 * sit_tooltip_set_icon_from_icon_name:
 * @tooltip: a `SitTooltip`
 * @icon_name: (nullable): an icon name
 *
 * Sets the icon of the tooltip (which is in front of the text) to be
 * the icon indicated by @icon_name with the size indicated
 * by @size.  If @icon_name is %NULL, the image will be hidden.
 */
void
sit_tooltip_set_icon_from_icon_name (SitTooltip  *tooltip,
				     const char *icon_name)
{
  g_return_if_fail (SIT_IS_TOOLTIP (tooltip));

  sit_tooltip_window_set_image_icon_from_name (SIT_TOOLTIP_WINDOW (tooltip->window),
                                               icon_name);
}

/**
 * sit_tooltip_set_icon_from_gicon:
 * @tooltip: a `SitTooltip`
 * @gicon: (nullable): a `GIcon` representing the icon
 *
 * Sets the icon of the tooltip (which is in front of the text)
 * to be the icon indicated by @gicon with the size indicated
 * by @size. If @gicon is %NULL, the image will be hidden.
 */
void
sit_tooltip_set_icon_from_gicon (SitTooltip  *tooltip,
				 GIcon       *gicon)
{
  g_return_if_fail (SIT_IS_TOOLTIP (tooltip));

  sit_tooltip_window_set_image_icon_from_gicon (SIT_TOOLTIP_WINDOW (tooltip->window),
                                                gicon);
}

/**
 * sit_tooltip_set_custom:
 * @tooltip: a `SitTooltip`
 * @custom_widget: (nullable): a `SitWidget`, or %NULL to unset the old custom widget.
 *
 * Replaces the widget packed into the tooltip with
 * @custom_widget. @custom_widget does not get destroyed when the tooltip goes
 * away.
 * By default a box with a `SitImage` and `SitLabel` is embedded in
 * the tooltip, which can be configured using sit_tooltip_set_markup()
 * and sit_tooltip_set_icon().
 */
void
sit_tooltip_set_custom (SitTooltip *tooltip,
			SitWidget  *custom_widget)
{
  g_return_if_fail (SIT_IS_TOOLTIP (tooltip));
  g_return_if_fail (custom_widget == NULL || SIT_IS_WIDGET (custom_widget));

  /* The custom widget has been updated from the query-tooltip
   * callback, so we do not want to reset the custom widget later on.
   */
  tooltip->custom_was_reset = TRUE;

  sit_tooltip_window_set_custom_widget (SIT_TOOLTIP_WINDOW (tooltip->window), custom_widget);
}

/**
 * sit_tooltip_set_tip_area:
 * @tooltip: a `SitTooltip`
 * @rect: a `SitRectangle`
 *
 * Sets the area of the widget, where the contents of this tooltip apply,
 * to be @rect (in widget coordinates).  This is especially useful for
 * properly setting tooltips on `SitTreeView` rows and cells, `SitIconViews`,
 * etc.
 *
 * For setting tooltips on `SitTreeView`, please refer to the convenience
 * functions for this: sit_tree_view_set_tooltip_row() and
 * sit_tree_view_set_tooltip_cell().
 */
void
sit_tooltip_set_tip_area (SitTooltip         *tooltip,
			  const SitRectangle *rect)
{
  g_return_if_fail (SIT_IS_TOOLTIP (tooltip));

  if (!rect)
    tooltip->tip_area_set = FALSE;
  else
    {
      tooltip->tip_area_set = TRUE;
      tooltip->tip_area = *rect;
    }
}

/*
 * sit_tooltip_trigger_tooltip_query:
 * @display: a `SitDisplay`
 *
 * Triggers a new tooltip query on @display, in order to update the current
 * visible tooltip, or to show/hide the current tooltip.  This function is
 * useful to call when, for example, the state of the widget changed by a
 * key press.
 */
void
sit_tooltip_trigger_tooltip_query (SitWidget *widget)
{
  SitDisplay *display;
  SitSeat *seat;
  SitDevice *device;
  SitSurface *surface;
  double px, py;
  int x, y;
  SitWidget *toplevel;
  SitWidget *target_widget;

  g_return_if_fail (SIT_IS_WIDGET (widget));

  display = sit_widget_get_display (widget);

  /* Trigger logic as if the mouse moved */
  seat = sit_display_get_default_seat (display);
  if (!seat)
    return;

  device = sit_seat_get_pointer (seat);
  if (!device)
    return;

  surface = sit_device_get_surface_at_position (device, &px, &py);
  if (!surface)
    return;

  toplevel = SIT_WIDGET (sit_widget_get_root (widget));
  if (toplevel == NULL)
    return;

  if (sit_native_get_surface (SIT_NATIVE (toplevel)) != surface)
    return;

  x = round (px);
  y = round (py);

  target_widget = _sit_widget_find_at_coords (surface, x, y, &x, &y);

  sit_tooltip_handle_event_internal (SIT_MOTION_NOTIFY, surface, target_widget, x, y);
}

static void
sit_tooltip_window_hide (SitWidget *widget,
			 gpointer   user_data)
{
  SitTooltip *tooltip = SIT_TOOLTIP (user_data);

  sit_tooltip_set_custom (tooltip, NULL);
}

SitWidget *
_sit_widget_find_at_coords (SitSurface *surface,
                            int        surface_x,
                            int        surface_y,
                            int       *widget_x,
                            int       *widget_y)
{
  SitWidget *event_widget;
  SitWidget *picked_widget;
  double x, y;
  double native_x, native_y;

  g_return_val_if_fail (SIT_IS_SURFACE (surface), NULL);

  event_widget = SIT_WIDGET (sit_native_get_for_surface (surface));

  if (!event_widget)
    return NULL;

  sit_native_get_surface_transform (SIT_NATIVE (event_widget), &native_x, &native_y);
  x = surface_x - native_x;
  y = surface_y - native_y;

  picked_widget = sit_widget_pick (event_widget, x, y, SIT_PICK_INSENSITIVE);

  if (picked_widget != NULL)
    {
      graphene_point_t p;

      if (!sit_widget_compute_point (event_widget, picked_widget,
                                     &GRAPHENE_POINT_INIT (x, y), &p))
        graphene_point_init (&p, x, y);
      x = p.x;
      y = p.y;
    }

  *widget_x = x;
  *widget_y = y;

  return picked_widget;
}

static int
tooltip_browse_mode_expired (gpointer data)
{
  SitTooltip *tooltip;
  SitDisplay *display;

  tooltip = SIT_TOOLTIP (data);

  tooltip->browse_mode_enabled = FALSE;
  tooltip->browse_mode_timeout_id = 0;

  if (tooltip->timeout_id)
    {
      g_source_remove (tooltip->timeout_id);
      tooltip->timeout_id = 0;
    }

  /* destroy tooltip */
  display = sit_widget_get_display (tooltip->window);
  g_object_set_qdata (G_OBJECT (display), quark_current_tooltip, NULL);

  return FALSE;
}

static void
sit_tooltip_display_closed (SitDisplay *display,
			    gboolean    was_error,
			    SitTooltip *tooltip)
{
  if (tooltip->timeout_id)
    {
      g_source_remove (tooltip->timeout_id);
      tooltip->timeout_id = 0;
    }

  g_object_set_qdata (G_OBJECT (display), quark_current_tooltip, NULL);
}

static void
native_weak_notify (gpointer data, GObject *former_object)
{
  SitTooltip *tooltip = data;

  sit_tooltip_window_set_relative_to (SIT_TOOLTIP_WINDOW (tooltip->window), NULL);
  tooltip->native = NULL;
}

static void
sit_tooltip_set_surface (SitTooltip *tooltip,
                         SitSurface  *surface)
{
  SitWidget *native;

  if (surface)
    native = SIT_WIDGET (sit_native_get_for_surface (surface));
  else
    native = NULL;

  if (tooltip->native == native)
    return;

  if (SIT_IS_TOOLTIP_WINDOW (native))
    return;

  if (tooltip->native)
    g_object_weak_unref (G_OBJECT (tooltip->native), native_weak_notify, tooltip);

  tooltip->native = native;

  if (tooltip->native)
    g_object_weak_ref (G_OBJECT (tooltip->native), native_weak_notify, tooltip);

  if (native)
    sit_tooltip_window_set_relative_to (SIT_TOOLTIP_WINDOW (tooltip->window), native);
  else
    sit_tooltip_window_set_relative_to (SIT_TOOLTIP_WINDOW (tooltip->window), NULL);
}

static gboolean
sit_tooltip_run_requery (SitWidget  **widget,
			 SitTooltip  *tooltip,
			 int         *x,
			 int         *y)
{
  gboolean has_tooltip = FALSE;
  gboolean return_value = FALSE;

  /* Reset tooltip */
  sit_tooltip_set_markup (tooltip, NULL);
  sit_tooltip_set_icon (tooltip, NULL);
  sit_tooltip_set_tip_area (tooltip, NULL);

  /* See if the custom widget is again set from the query-tooltip
   * callback.
   */
  tooltip->custom_was_reset = FALSE;

  do
    {
      has_tooltip = sit_widget_get_has_tooltip (*widget);

      if (has_tooltip)
        return_value = sit_widget_query_tooltip (*widget, *x, *y, FALSE, tooltip);

      if (!return_value)
        {
          SitWidget *parent = sit_widget_get_parent (*widget);

          if (SIT_IS_NATIVE (*widget))
            break;

          if (parent)
            {
              graphene_point_t r = GRAPHENE_POINT_INIT (*x, *y);
              graphene_point_t p;

              if (!sit_widget_compute_point (*widget, parent, &r, &p))
                break;

              *x = p.x;
              *y = p.y;
            }

          *widget = parent;
        }
      else
        break;
    }
  while (*widget);

  /* If the custom widget was not reset in the query-tooltip
   * callback, we clear it here.
   */
  if (!tooltip->custom_was_reset)
    sit_tooltip_set_custom (tooltip, NULL);

  return return_value;
}

static void
sit_tooltip_position (SitTooltip *tooltip,
		      SitDisplay *display,
		      SitWidget  *new_tooltip_widget,
                      SitDevice  *device)
{
  SitSettings *settings;
  graphene_rect_t anchor_bounds;
  SitRectangle anchor_rect;
  SitSurface *effective_toplevel;
  SitWidget *toplevel;
  int rect_anchor_dx = 0;
  int cursor_size;
  int anchor_rect_padding;
  double native_x, native_y;

  sit_widget_realize (SIT_WIDGET (tooltip->window));

  tooltip->tooltip_widget = new_tooltip_widget;

  toplevel = SIT_WIDGET (sit_widget_get_native (new_tooltip_widget));
  sit_native_get_surface_transform (SIT_NATIVE (toplevel), &native_x, &native_y);

  if (sit_widget_compute_bounds (new_tooltip_widget, toplevel, &anchor_bounds))
    {
      anchor_rect = (SitRectangle) {
        floorf (anchor_bounds.origin.x + native_x),
        floorf (anchor_bounds.origin.y + native_y),
        ceilf (anchor_bounds.size.width),
        ceilf (anchor_bounds.size.height)
      };
    }
  else
    {
      anchor_rect = (SitRectangle) { 0, 0, 0, 0 };
    }

  settings = sit_settings_get_for_display (display);
  g_object_get (settings,
                "sit-cursor-theme-size", &cursor_size,
                NULL);

  if (cursor_size == 0)
    cursor_size = 16;

  if (device)
    anchor_rect_padding = MAX (4, cursor_size - 32);
  else
    anchor_rect_padding = 4;

  anchor_rect.x -= anchor_rect_padding;
  anchor_rect.y -= anchor_rect_padding;
  anchor_rect.width += anchor_rect_padding * 2;
  anchor_rect.height += anchor_rect_padding * 2;

  if (device)
    {
      const int max_x_distance = 32;
      const int max_centered_width = 160;
      /* Max dock item + default padding */
      const int max_anchor_rect_height = 96 + 8;
      double px, py;
      int pointer_x, pointer_y;

      /*
       * For pointer position triggered tooltips, implement the following
       * semantics:
       *
       * If the anchor rectangle is too tall (meaning if we'd be constrained
       * and flip, it'd flip too far away), rely only on the pointer position
       * to position the tooltip. The approximate pointer cursor rectangle is
       * used as an anchor rectangle.
       *
       * If the anchor rectangle isn't too tall, make sure the tooltip isn't too
       * far away from the pointer position.
       */
      effective_toplevel = sit_native_get_surface (SIT_NATIVE (toplevel));
      sit_surface_get_device_position (effective_toplevel, device, &px, &py, NULL);
      pointer_x = round (px);
      pointer_y = round (py);

      if (anchor_rect.height > max_anchor_rect_height)
        {
          anchor_rect.x = pointer_x - 4;
          anchor_rect.y = pointer_y - 4;
          anchor_rect.width = cursor_size;
          anchor_rect.height = cursor_size;
        }
      else if (anchor_rect.width > max_centered_width)
        {
          int anchor_point_x;
          int x_distance;

          anchor_point_x = anchor_rect.x + anchor_rect.width / 2;
          x_distance = pointer_x - anchor_point_x;

          if (x_distance > max_x_distance)
            rect_anchor_dx = x_distance - max_x_distance;
          else if (x_distance < -max_x_distance)
            rect_anchor_dx = x_distance + max_x_distance;
        }
    }

  sit_tooltip_window_position (SIT_TOOLTIP_WINDOW (tooltip->window),
                               &anchor_rect,
                               SIT_GRAVITY_SOUTH,
                               SIT_GRAVITY_NORTH,
                               SIT_ANCHOR_FLIP_Y | SIT_ANCHOR_SLIDE_X,
                               rect_anchor_dx, 0);
}

static void
sit_tooltip_show_tooltip (SitDisplay *display)
{
  double px, py;
  int x, y;
  SitSurface *surface;
  SitWidget *tooltip_widget;
  SitSeat *seat;
  SitDevice *device;
  SitTooltip *tooltip;
  gboolean return_value = FALSE;

  tooltip = g_object_get_qdata (G_OBJECT (display), quark_current_tooltip);

  if (!tooltip->native)
    return;

  surface = sit_native_get_surface (SIT_NATIVE (tooltip->native));

  seat = sit_display_get_default_seat (display);
  if (seat)
    device = sit_seat_get_pointer (seat);
  else
    device = NULL;

  if (device)
    sit_surface_get_device_position (surface, device, &px, &py, NULL);
  else
    px = py = 0;

  x = round (px);
  y = round (py);

  tooltip_widget = _sit_widget_find_at_coords (surface, x, y, &x, &y);

  if (!tooltip_widget)
    return;

  return_value = sit_tooltip_run_requery (&tooltip_widget, tooltip, &x, &y);
  if (!return_value)
    return;

  /* FIXME: should use tooltip->window iso tooltip->window */
  if (display != sit_widget_get_display (tooltip->window))
    {
      g_signal_handlers_disconnect_by_func (display,
                                            sit_tooltip_display_closed,
                                            tooltip);

      sit_window_set_display (SIT_WINDOW (tooltip->window), display);

      g_signal_connect (display, "closed",
                        G_CALLBACK (sit_tooltip_display_closed), tooltip);
    }

  sit_tooltip_position (tooltip, display, tooltip_widget, device);

  sit_widget_set_visible (SIT_WIDGET (tooltip->window), TRUE);

  /* Now a tooltip is visible again on the display, make sure browse
   * mode is enabled.
   */
  tooltip->browse_mode_enabled = TRUE;
  if (tooltip->browse_mode_timeout_id)
    {
      g_source_remove (tooltip->browse_mode_timeout_id);
      tooltip->browse_mode_timeout_id = 0;
    }
}

static void
sit_tooltip_hide_tooltip (SitTooltip *tooltip)
{
  guint timeout = BROWSE_DISABLE_TIMEOUT;

  if (!tooltip)
    return;

  if (tooltip->timeout_id)
    {
      g_source_remove (tooltip->timeout_id);
      tooltip->timeout_id = 0;
    }

  if (!SIT_TOOLTIP_VISIBLE (tooltip))
    return;

  tooltip->tooltip_widget = NULL;

  /* The tooltip is gone, after (by default, should be configurable) 500ms
   * we want to turn off browse mode
   */
  if (!tooltip->browse_mode_timeout_id)
    {
      tooltip->browse_mode_timeout_id =
        g_timeout_add_full (0, timeout,
                            tooltip_browse_mode_expired,
                            g_object_ref (tooltip),
                            g_object_unref);
      sit_source_set_static_name_by_id (tooltip->browse_mode_timeout_id, "[sit] tooltip_browse_mode_expired");
    }

  if (tooltip->window)
    sit_widget_set_visible (tooltip->window, FALSE);
}

static int
tooltip_popup_timeout (gpointer data)
{
  SitDisplay *display;
  SitTooltip *tooltip;

  display = SIT_DISPLAY (data);
  tooltip = g_object_get_qdata (G_OBJECT (display), quark_current_tooltip);

  /* This usually does not happen.  However, it does occur in language
   * bindings were reference counting of objects behaves differently.
   */
  if (!tooltip)
    return FALSE;

  sit_tooltip_show_tooltip (display);

  tooltip->timeout_id = 0;

  return FALSE;
}

static void
sit_tooltip_start_delay (SitDisplay *display)
{
  guint timeout;
  SitTooltip *tooltip;

  tooltip = g_object_get_qdata (G_OBJECT (display), quark_current_tooltip);

  if (!tooltip || SIT_TOOLTIP_VISIBLE (tooltip))
    return;

  if (tooltip->timeout_id)
    g_source_remove (tooltip->timeout_id);

  if (tooltip->browse_mode_enabled)
    timeout = BROWSE_TIMEOUT;
  else
    timeout = HOVER_TIMEOUT;

  tooltip->timeout_id = g_timeout_add_full (0, timeout,
                                            tooltip_popup_timeout,
                                            g_object_ref (display),
                                            g_object_unref);
  sit_source_set_static_name_by_id (tooltip->timeout_id, "[sit] tooltip_popup_timeout");
}

void
_sit_tooltip_hide (SitWidget *widget)
{
  SitDisplay *display;
  SitTooltip *tooltip;

  display = sit_widget_get_display (widget);
  tooltip = g_object_get_qdata (G_OBJECT (display), quark_current_tooltip);

  if (!tooltip || !tooltip->window || !tooltip->tooltip_widget)
    return;

  if (widget == tooltip->tooltip_widget)
    sit_tooltip_hide_tooltip (tooltip);
}

static gboolean
tooltips_enabled (SitEvent *event)
{
  SitDevice *source_device;
  SitInputSource source;
  SitModifierType event_state = 0;

  switch ((guint)sit_event_get_event_type (event))
    {
    case SIT_ENTER_NOTIFY:
    case SIT_LEAVE_NOTIFY:
    case SIT_BUTTON_PRESS:
    case SIT_KEY_PRESS:
    case SIT_DRAG_ENTER:
    case SIT_GRAB_BROKEN:
    case SIT_MOTION_NOTIFY:
    case SIT_TOUCH_UPDATE:
    case SIT_SCROLL:
      break; /* OK */

    default:
      return FALSE;
    }

  event_state = sit_event_get_modifier_state (event);
  if ((event_state &
       (SIT_BUTTON1_MASK |
        SIT_BUTTON2_MASK |
        SIT_BUTTON3_MASK |
        SIT_BUTTON4_MASK |
        SIT_BUTTON5_MASK)) != 0)
    return FALSE;

  source_device = sit_event_get_device (event);

  if (!source_device)
    return FALSE;

  source = sit_device_get_source (source_device);

  if (source != SIT_SOURCE_TOUCHSCREEN)
    return TRUE;

  return FALSE;
}

void
_sit_tooltip_handle_event (SitWidget *target,
                           SitEvent  *event)
{
  SitEventType event_type;
  SitSurface *surface;
  double x, y;
  double nx, ny;
  SitNative *native;

  if (!tooltips_enabled (event))
    return;

  native = sit_widget_get_native (target);
  if (!native)
    return;

  event_type = sit_event_get_event_type (event);

  /* ignore synthetic motion events */
  if (event_type == SIT_MOTION_NOTIFY &&
      sit_event_get_time (event) == SIT_CURRENT_TIME)
    return;

  surface = sit_event_get_surface (event);
  if (sit_event_get_position (event, &x, &y))
    {
      graphene_point_t p;
      sit_native_get_surface_transform (native, &nx, &ny);
      if (!sit_widget_compute_point (SIT_WIDGET (native), target,
                                     &GRAPHENE_POINT_INIT (x - nx, y - ny), &p))
        graphene_point_init (&p, x - nx, y - ny);
      x = p.x;
      y = p.y;
    }
  sit_tooltip_handle_event_internal (event_type, surface, target, x, y);
}

/* dx/dy must be in @target_widget's coordinates */
static void
sit_tooltip_handle_event_internal (SitEventType   event_type,
                                   SitSurface    *surface,
                                   SitWidget     *target_widget,
                                   double         dx,
                                   double         dy)
{
  int x = dx, y = dy;
  SitDisplay *display;
  SitTooltip *tooltip;

  display = sit_surface_get_display (surface);
  tooltip = g_object_get_qdata (G_OBJECT (display), quark_current_tooltip);

  if (tooltip)
    sit_tooltip_set_surface (tooltip, surface);

  /* Hide the tooltip when there's no new tooltip widget */
  if (!target_widget)
    {
      if (tooltip)
	sit_tooltip_hide_tooltip (tooltip);

      return;
    }

  switch ((guint) event_type)
    {
      case SIT_BUTTON_PRESS:
      case SIT_KEY_PRESS:
      case SIT_DRAG_ENTER:
      case SIT_GRAB_BROKEN:
      case SIT_SCROLL:
	sit_tooltip_hide_tooltip (tooltip);
	break;

      case SIT_MOTION_NOTIFY:
      case SIT_ENTER_NOTIFY:
      case SIT_LEAVE_NOTIFY:
	if (tooltip)
	  {
	    gboolean tip_area_set;
            SitRectangle tip_area;
	    gboolean hide_tooltip;

	    tip_area_set = tooltip->tip_area_set;
	    tip_area = tooltip->tip_area;

	    sit_tooltip_run_requery (&target_widget, tooltip, &x, &y);

	    /* Leave notify should override the query function */
	    hide_tooltip = (event_type == SIT_LEAVE_NOTIFY);

	    /* Is the pointer above another widget now? */
	    if (SIT_TOOLTIP_VISIBLE (tooltip))
	      hide_tooltip |= target_widget != tooltip->tooltip_widget;

	    /* Did the pointer move out of the previous "context area"? */
	    if (tip_area_set)
	      hide_tooltip |= !sit_rectangle_contains_point (&tip_area, x, y);

	    if (hide_tooltip)
	      sit_tooltip_hide_tooltip (tooltip);
	    else
	      sit_tooltip_start_delay (display);
	  }
	else
	  {
	    /* Need a new tooltip for this display */
	    tooltip = g_object_new (SIT_TYPE_TOOLTIP, NULL);
	    g_object_set_qdata_full (G_OBJECT (display), quark_current_tooltip,
				     tooltip, g_object_unref);
	    g_signal_connect (display, "closed",
			      G_CALLBACK (sit_tooltip_display_closed), tooltip);

	    sit_tooltip_set_surface (tooltip, surface);

	    sit_tooltip_start_delay (display);
	  }
	break;

      default:
	break;
    }
}

void
sit_tooltip_maybe_allocate (SitNative *native)
{
  SitDisplay *display = sit_widget_get_display (SIT_WIDGET (native));
  SitTooltip *tooltip;

  tooltip = g_object_get_qdata (G_OBJECT (display), quark_current_tooltip);
  if (!tooltip || SIT_NATIVE (tooltip->native) != native)
    return;

  sit_tooltip_window_present (SIT_TOOLTIP_WINDOW (tooltip->window));
}

void
sit_tooltip_unset_surface (SitNative *native)
{
  SitDisplay *display = sit_widget_get_display (SIT_WIDGET (native));
  SitTooltip *tooltip;

  tooltip = g_object_get_qdata (G_OBJECT (display), quark_current_tooltip);
  if (!tooltip || SIT_NATIVE (tooltip->native) != native)
    return;

  sit_tooltip_set_surface (tooltip, NULL);
}
