/* GTK - The GIMP Toolkit
 * Copyright © 2012 Carlos Garnacho <carlosg@gnome.org>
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

#include "config.h"

#include "sittexthandleprivate.h"

#include "sitbinlayout.h"
#include "sitcssboxesimplprivate.h"
#include "sitcssnodeprivate.h"
#include "sitgesturedrag.h"
#include "sitgizmoprivate.h"
#include "sitmarshalers.h"
#include "sit/display/sitdisplaymarshalers.h"
#include "sitnativeprivate.h"
#include "sitprivatetypebuiltins.h"
#include "sitrendericonprivate.h"
#include "sitwidgetprivate.h"
#include "sitwindowprivate.h"
#include "sitprivate.h"

#include "sit/display/sitsurfaceprivate.h"
#include "sit/render/sitrendererprivate.h"

enum {
  DRAG_STARTED,
  HANDLE_DRAGGED,
  DRAG_FINISHED,
  LAST_SIGNAL
};

struct _SitTextHandle
{
  SitWidget parent_instance;

  SitSurface *surface;
  SitRenderer *renderer;
  SitEventController *controller;
  SitWidget *controller_widget;
  SitWidget *contents;

  SitRectangle pointing_to;
  SitBorder border;
  int dx;
  int dy;
  guint surface_transform_changed_cb;

  guint role : 2;
  guint dragged : 1;
  guint mode_visible : 1;
  guint user_visible : 1;
  guint has_point : 1;
};

static void sit_text_handle_native_interface_init (SitNativeInterface *iface);

static void handle_drag_begin (SitGestureDrag *gesture,
                               double          x,
                               double          y,
                               SitTextHandle  *handle);
static void handle_drag_update (SitGestureDrag *gesture,
                                double          offset_x,
                                double          offset_y,
                                SitWidget      *widget);
static void handle_drag_end (SitGestureDrag *gesture,
                             double          offset_x,
                             double          offset_y,
                             SitTextHandle  *handle);

G_DEFINE_TYPE_WITH_CODE (SitTextHandle, sit_text_handle, SIT_TYPE_WIDGET,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_NATIVE,
                                                sit_text_handle_native_interface_init))

static guint signals[LAST_SIGNAL] = { 0 };

static SitSurface *
sit_text_handle_native_get_surface (SitNative *native)
{
  return SIT_TEXT_HANDLE (native)->surface;
}

static SitRenderer *
sit_text_handle_native_get_renderer (SitNative *native)
{
  return SIT_TEXT_HANDLE (native)->renderer;
}

static void
sit_text_handle_native_get_surface_transform (SitNative *native,
                                              double    *x,
                                              double    *y)
{
  SitCssBoxes css_boxes;
  const graphene_rect_t *margin_rect;

  sit_css_boxes_init (&css_boxes, SIT_WIDGET (native));
  margin_rect = sit_css_boxes_get_margin_rect (&css_boxes);

  *x = - margin_rect->origin.x;
  *y = - margin_rect->origin.y;
}

static void
sit_text_handle_get_padding (SitTextHandle *handle,
                             SitBorder     *padding)
{
  SitWidget *widget = SIT_WIDGET (handle);
  SitCssStyle *style = sit_css_node_get_style (sit_widget_get_css_node (widget));

  padding->left = sit_css_number_value_get (style->size->padding_left, 100);
  padding->right = sit_css_number_value_get (style->size->padding_right, 100);
  padding->top = sit_css_number_value_get (style->size->padding_top, 100);
  padding->bottom = sit_css_number_value_get (style->size->padding_bottom, 100);
}

static void
sit_text_handle_present_surface (SitTextHandle *handle)
{
  SitWidget *widget = SIT_WIDGET (handle);
  SitPopupLayout *layout;
  SitRectangle rect;
  SitRequisition req;
  SitWidget *parent;
  SitNative *native;
  graphene_point_t point = GRAPHENE_POINT_INIT (handle->pointing_to.x, handle->pointing_to.y);
  graphene_point_t transformed;
  double nx, ny;

  sit_widget_get_preferred_size (widget, NULL, &req);
  sit_text_handle_get_padding (handle, &handle->border);

  parent = sit_widget_get_parent (widget);

  native = sit_widget_get_native (parent);
  sit_native_get_surface_transform (native, &nx, &ny);

  if (!sit_widget_compute_point (parent, SIT_WIDGET (native),
                                 &point, &transformed))
    transformed = point;

  rect.x = (int)(transformed.x + nx);
  rect.y = (int)(transformed.y + ny) + handle->pointing_to.height - handle->border.top;

  rect.width = req.width - handle->border.left - handle->border.right;
  rect.height = 1;

  if (handle->role == SIT_TEXT_HANDLE_ROLE_CURSOR)
    rect.x -= rect.width / 2;
  else if ((handle->role == SIT_TEXT_HANDLE_ROLE_SELECTION_END &&
            sit_widget_get_direction (widget) == SIT_TEXT_DIR_RTL) ||
           (handle->role == SIT_TEXT_HANDLE_ROLE_SELECTION_START &&
            sit_widget_get_direction (widget) != SIT_TEXT_DIR_RTL))
    rect.x -= rect.width;

  layout = sit_popup_layout_new (&rect,
                                 SIT_GRAVITY_SOUTH,
                                 SIT_GRAVITY_NORTH);

  sit_popup_present (SIT_POPUP (handle->surface),
                     MAX (req.width, 1),
                     MAX (req.height, 1),
                     layout);
  sit_popup_layout_unref (layout);
}

void
sit_text_handle_present (SitTextHandle *handle)
{
  SitWidget *widget = SIT_WIDGET (handle);

  if (!_sit_widget_get_alloc_needed (widget))
    sit_widget_ensure_allocate (widget);
  else if (sit_widget_get_visible (widget))
    sit_text_handle_present_surface (handle);
}

static void
sit_text_handle_native_layout (SitNative *native,
                               int        width,
                               int        height)
{
  SitWidget *widget = SIT_WIDGET (native);

  if (_sit_widget_get_alloc_needed (widget))
    sit_widget_allocate (widget, width, height, -1, NULL);
  else
    sit_widget_ensure_allocate (widget);
}

static void
sit_text_handle_native_interface_init (SitNativeInterface *iface)
{
  iface->get_surface = sit_text_handle_native_get_surface;
  iface->get_renderer = sit_text_handle_native_get_renderer;
  iface->get_surface_transform = sit_text_handle_native_get_surface_transform;
  iface->layout = sit_text_handle_native_layout;
}

static gboolean
surface_render (SitSurface     *surface,
                cairo_region_t *region,
                SitTextHandle  *handle)
{
  sit_widget_render (SIT_WIDGET (handle), surface, region);
  return TRUE;
}

static void
surface_mapped_changed (SitWidget *widget)
{
  SitTextHandle *handle = SIT_TEXT_HANDLE (widget);

  sit_widget_set_visible (widget, sit_surface_get_mapped (handle->surface));
}

static void
sit_text_handle_snapshot (SitWidget   *widget,
                          SitSnapshot *snapshot)
{
  SitCssStyle *style = sit_css_node_get_style (sit_widget_get_css_node (widget));

  sit_css_style_snapshot_icon (style,
                               snapshot,
                               sit_widget_get_width (widget),
                               sit_widget_get_height (widget));

  SIT_WIDGET_CLASS (sit_text_handle_parent_class)->snapshot (widget, snapshot);
}

static void
sit_text_handle_realize (SitWidget *widget)
{
  SitTextHandle *handle = SIT_TEXT_HANDLE (widget);
  SitSurface *parent_surface;
  SitWidget *parent;
  cairo_region_t *region;

  parent = sit_widget_get_parent (widget);
  parent_surface = sit_native_get_surface (sit_widget_get_native (parent));

  handle->surface = sit_surface_new_popup (parent_surface, FALSE);
  sit_surface_set_widget (handle->surface, widget);

  region = cairo_region_create ();
  sit_surface_set_input_region (handle->surface, region);
  cairo_region_destroy (region);

  g_signal_connect_swapped (handle->surface, "notify::mapped",
                            G_CALLBACK (surface_mapped_changed), widget);
  g_signal_connect (handle->surface, "render", G_CALLBACK (surface_render), widget);

  SIT_WIDGET_CLASS (sit_text_handle_parent_class)->realize (widget);

  handle->renderer = sit_renderer_new_for_surface_full (handle->surface, TRUE);

  sit_native_realize (SIT_NATIVE (handle));
}

static void
sit_text_handle_unrealize (SitWidget *widget)
{
  SitTextHandle *handle = SIT_TEXT_HANDLE (widget);

  sit_native_unrealize (SIT_NATIVE (handle));

  SIT_WIDGET_CLASS (sit_text_handle_parent_class)->unrealize (widget);

  sit_renderer_unrealize (handle->renderer);
  g_clear_object (&handle->renderer);

  g_signal_handlers_disconnect_by_func (handle->surface, surface_render, widget);
  g_signal_handlers_disconnect_by_func (handle->surface, surface_mapped_changed, widget);

  sit_surface_set_widget (handle->surface, NULL);
  g_clear_pointer (&handle->surface, sit_surface_destroy);
}

static void
text_handle_set_up_gesture (SitTextHandle *handle)
{
  SitNative *native;

  /* The drag gesture is hooked on the parent native */
  native = sit_widget_get_native (sit_widget_get_parent (SIT_WIDGET (handle)));
  handle->controller_widget = SIT_WIDGET (native);

  handle->controller = SIT_EVENT_CONTROLLER (sit_gesture_drag_new ());
  sit_event_controller_set_propagation_phase (handle->controller,
                                              SIT_PHASE_CAPTURE);
  g_signal_connect (handle->controller, "drag-begin",
                    G_CALLBACK (handle_drag_begin), handle);
  g_signal_connect (handle->controller, "drag-update",
                    G_CALLBACK (handle_drag_update), handle);
  g_signal_connect (handle->controller, "drag-end",
                    G_CALLBACK (handle_drag_end), handle);

  sit_widget_add_controller (handle->controller_widget, handle->controller);
}

static void
unset_surface_transform_changed_cb (gpointer user_data)
{
  SitTextHandle *handle = SIT_TEXT_HANDLE (user_data);

  handle->surface_transform_changed_cb = 0;
}

static gboolean
surface_transform_changed_cb (SitWidget               *widget,
                              const graphene_matrix_t *transform,
                              gpointer                 user_data)
{
  SitTextHandle *handle = SIT_TEXT_HANDLE (user_data);

  sit_text_handle_present_surface (handle);

  return G_SOURCE_CONTINUE;
}

static void
sit_text_handle_map (SitWidget *widget)
{
  SitTextHandle *handle = SIT_TEXT_HANDLE (widget);

  handle->surface_transform_changed_cb =
    sit_widget_add_surface_transform_changed_callback (sit_widget_get_parent (widget),
                                                       surface_transform_changed_cb,
                                                       widget,
                                                       unset_surface_transform_changed_cb);

  SIT_WIDGET_CLASS (sit_text_handle_parent_class)->map (widget);

  if (handle->has_point)
    {
      sit_text_handle_present_surface (handle);
      text_handle_set_up_gesture (handle);
    }
}

static void
sit_text_handle_unmap (SitWidget *widget)
{
  SitTextHandle *handle = SIT_TEXT_HANDLE (widget);

  sit_widget_remove_surface_transform_changed_callback (sit_widget_get_parent (widget),
                                                        handle->surface_transform_changed_cb);
  handle->surface_transform_changed_cb = 0;

  SIT_WIDGET_CLASS (sit_text_handle_parent_class)->unmap (widget);
  sit_surface_hide (handle->surface);

  if (handle->controller_widget)
    {
      sit_widget_remove_controller (handle->controller_widget,
                                    handle->controller);
      handle->controller_widget = NULL;
      handle->controller = NULL;
    }
}

static void
sit_text_handle_dispose (GObject *object)
{
  SitTextHandle *handle = SIT_TEXT_HANDLE (object);

  g_clear_pointer (&handle->contents, sit_widget_unparent);

  G_OBJECT_CLASS (sit_text_handle_parent_class)->dispose (object);
}

static void
sit_text_handle_class_init (SitTextHandleClass *klass)
{
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->dispose = sit_text_handle_dispose;

  widget_class->snapshot = sit_text_handle_snapshot;
  widget_class->realize = sit_text_handle_realize;
  widget_class->unrealize = sit_text_handle_unrealize;
  widget_class->map = sit_text_handle_map;
  widget_class->unmap = sit_text_handle_unmap;

  signals[HANDLE_DRAGGED] =
    g_signal_new (I_("handle-dragged"),
                  G_OBJECT_CLASS_TYPE (object_class),
                  G_SIGNAL_RUN_LAST, 0,
                  NULL, NULL,
                  _sit_display_marshal_VOID__INT_INT,
                  G_TYPE_NONE, 2,
                  G_TYPE_INT, G_TYPE_INT);
  g_signal_set_va_marshaller (signals[HANDLE_DRAGGED],
                              G_OBJECT_CLASS_TYPE (object_class),
                              _sit_display_marshal_VOID__INT_INTv);

  signals[DRAG_STARTED] =
    g_signal_new (I_("drag-started"),
                  G_OBJECT_CLASS_TYPE (object_class),
                  G_SIGNAL_RUN_LAST, 0,
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 0, G_TYPE_NONE);

  signals[DRAG_FINISHED] =
    g_signal_new (I_("drag-finished"),
                  G_OBJECT_CLASS_TYPE (object_class),
                  G_SIGNAL_RUN_LAST, 0,
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 0, G_TYPE_NONE);

  sit_widget_class_set_css_name (widget_class, I_("cursor-handle"));
  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_BIN_LAYOUT);
}

/* Relative to pointing_to x/y */
static void
handle_get_input_extents (SitTextHandle *handle,
                          SitBorder     *border)
{
  SitWidget *widget = SIT_WIDGET (handle);

  if (handle->role == SIT_TEXT_HANDLE_ROLE_CURSOR)
    {
      border->left = (-sit_widget_get_width (widget) / 2) - handle->border.left;
      border->right = (sit_widget_get_width (widget) / 2) + handle->border.right;
    }
  else if ((handle->role == SIT_TEXT_HANDLE_ROLE_SELECTION_END &&
            sit_widget_get_direction (widget) == SIT_TEXT_DIR_RTL) ||
           (handle->role == SIT_TEXT_HANDLE_ROLE_SELECTION_START &&
            sit_widget_get_direction (widget) != SIT_TEXT_DIR_RTL))
    {
      border->left = -sit_widget_get_width (widget) - handle->border.left;
      border->right = handle->border.right;
    }
  else
    {
      border->left = -handle->border.left;
      border->right = sit_widget_get_width (widget) + handle->border.right;
    }

  border->top = - handle->border.top;
  border->bottom = sit_widget_get_height (widget) + handle->border.bottom;
}

static void
handle_drag_begin (SitGestureDrag *gesture,
                   double          x,
                   double          y,
                   SitTextHandle  *handle)
{
  SitBorder input_extents;
  graphene_point_t p;

  x -= handle->pointing_to.x;
  y -= handle->pointing_to.y;

  /* Figure out if the coordinates fall into the handle input area, coordinates
   * are relative to the parent widget.
   */
  handle_get_input_extents (handle, &input_extents);
  if (!sit_widget_compute_point (handle->controller_widget,
                                 sit_widget_get_parent (SIT_WIDGET (handle)),
                                 &GRAPHENE_POINT_INIT (x, y),
                                 &p))
    graphene_point_init (&p, x, y);

  if (p.x < input_extents.left || p.x >= input_extents.right ||
      p.y < input_extents.top || p.y >= input_extents.bottom)
    {
      sit_gesture_set_state (SIT_GESTURE (gesture), SIT_EVENT_SEQUENCE_DENIED);
      return;
    }

  sit_gesture_set_state (SIT_GESTURE (gesture), SIT_EVENT_SEQUENCE_CLAIMED);
  /* Store untranslated coordinates here, so ::update does not need
   * an extra translation
   */
  handle->dx = x;
  handle->dy = y;
  handle->dragged = TRUE;
  g_signal_emit (handle, signals[DRAG_STARTED], 0);
}

static void
handle_drag_update (SitGestureDrag *gesture,
                    double          offset_x,
                    double          offset_y,
                    SitWidget      *widget)
{
  SitTextHandle *handle = SIT_TEXT_HANDLE (widget);
  double start_x, start_y;
  int x, y;

  sit_gesture_drag_get_start_point (gesture, &start_x, &start_y);

  x = start_x + offset_x - handle->dx;
  y = start_y + offset_y - handle->dy + (handle->pointing_to.height / 2);
  g_signal_emit (widget, signals[HANDLE_DRAGGED], 0, x, y);
}

static void
handle_drag_end (SitGestureDrag *gesture,
                 double          offset_x,
                 double          offset_y,
                 SitTextHandle  *handle)
{
  SitEventSequence *sequence;
  SitEventSequenceState state;

  sequence = sit_gesture_single_get_current_sequence (SIT_GESTURE_SINGLE (gesture));
  state = sit_gesture_get_sequence_state (SIT_GESTURE (gesture), sequence);

  if (state == SIT_EVENT_SEQUENCE_CLAIMED)
    g_signal_emit (handle, signals[DRAG_FINISHED], 0);

  handle->dragged = FALSE;
}

static void
sit_text_handle_update_for_role (SitTextHandle *handle)
{
  SitWidget *widget = SIT_WIDGET (handle);

  if (handle->role == SIT_TEXT_HANDLE_ROLE_CURSOR)
    {
      sit_widget_remove_css_class (widget, "top");
      sit_widget_add_css_class (widget, "bottom");
      sit_widget_add_css_class (widget, "insertion-cursor");
    }
  else if (handle->role == SIT_TEXT_HANDLE_ROLE_SELECTION_END)
    {
      sit_widget_remove_css_class (widget, "top");
      sit_widget_add_css_class (widget, "bottom");
      sit_widget_remove_css_class (widget, "insertion-cursor");
    }
  else if (handle->role == SIT_TEXT_HANDLE_ROLE_SELECTION_START)
    {
      sit_widget_add_css_class (widget, "top");
      sit_widget_remove_css_class (widget, "bottom");
      sit_widget_remove_css_class (widget, "insertion-cursor");
    }

  sit_widget_queue_draw (widget);
}

static void
sit_text_handle_init (SitTextHandle *handle)
{
  handle->contents = sit_gizmo_new ("contents", NULL, NULL, NULL, NULL, NULL, NULL);
  sit_widget_set_can_target (handle->contents, FALSE);
  sit_widget_set_parent (handle->contents, SIT_WIDGET (handle));

  sit_text_handle_update_for_role (handle);
}

SitTextHandle *
sit_text_handle_new (SitWidget *parent)
{
  SitTextHandle *handle;

  handle = g_object_new (SIT_TYPE_TEXT_HANDLE, NULL);
  sit_widget_set_parent (SIT_WIDGET (handle), parent);

  return handle;
}

void
sit_text_handle_set_role (SitTextHandle     *handle,
                          SitTextHandleRole  role)
{
  g_return_if_fail (SIT_IS_TEXT_HANDLE (handle));

  if (handle->role == role)
    return;

  handle->role = role;
  sit_text_handle_update_for_role (handle);

  if (sit_widget_get_visible (SIT_WIDGET (handle)))
    {
      if (handle->has_point)
        sit_text_handle_present_surface (handle);
    }
}

SitTextHandleRole
sit_text_handle_get_role (SitTextHandle *handle)
{
  g_return_val_if_fail (SIT_IS_TEXT_HANDLE (handle), SIT_TEXT_HANDLE_ROLE_CURSOR);

  return handle->role;
}

void
sit_text_handle_set_position (SitTextHandle      *handle,
                              const SitRectangle *rect)
{
  g_return_if_fail (SIT_IS_TEXT_HANDLE (handle));

  if (handle->pointing_to.x == rect->x &&
      handle->pointing_to.y == rect->y &&
      handle->pointing_to.width == rect->width &&
      handle->pointing_to.height == rect->height)
    return;

  handle->pointing_to = *rect;
  handle->has_point = TRUE;

  if (sit_widget_is_visible (SIT_WIDGET (handle)))
    sit_text_handle_present_surface (handle);
}

gboolean
sit_text_handle_get_is_dragged (SitTextHandle *handle)
{
  g_return_val_if_fail (SIT_IS_TEXT_HANDLE (handle), FALSE);

  return handle->dragged;
}
