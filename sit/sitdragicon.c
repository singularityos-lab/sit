/* GTK - The GIMP Toolkit
 * Copyright 2019 Matthias Clasen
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

#include "sitdragicon.h"

#include "sitwidgetprivate.h"
#include "sitcssstyleprivate.h"
#include "sitcsstypesprivate.h"
#include "sitnativeprivate.h"
#include "sitpicture.h"
#include "sitcssboxesimplprivate.h"
#include "sitcssnumbervalueprivate.h"

#include "sit/display/sitsurfaceprivate.h"
#include "sit/display/sitdragsurfacesize.h"
#include "sit/render/sitrendererprivate.h"

/* for the drag icons */
#include "sitcolorswatchprivate.h"
#include "sitimage.h"
#include "sitlabel.h"
#include "sit/render/sitrendernodepaintableprivate.h"
#include "sittextutilprivate.h"


/**
 * SitDragIcon:
 *
 * A `SitRoot` implementation for drag icons.
 *
 * A drag icon moves with the pointer during a Drag-and-Drop operation
 * and is destroyed when the drag ends.
 *
 * To set up a drag icon and associate it with an ongoing drag operation,
 * use [ctor@Sit.DragIcon.get_for_drag] to get the icon for a drag. You can
 * then use it like any other widget and use [method@Sit.DragIcon.set_child]
 * to set whatever widget should be used for the drag icon.
 *
 * Keep in mind that drag icons do not allow user input.
 */
struct _SitDragIcon
{
  SitWidget parent_instance;

  SitSurface *surface;
  SitRenderer *renderer;
  SitWidget *child;
};

struct _SitDragIconClass
{
  SitWidgetClass parent_class;
};

enum {
  PROP_0,
  PROP_CHILD,

  LAST_ARG
};

static GParamSpec *properties[LAST_ARG] = { NULL, };

static void sit_drag_icon_root_init   (SitRootInterface *iface);
static void sit_drag_icon_native_init (SitNativeInterface *iface);

G_DEFINE_TYPE_WITH_CODE (SitDragIcon, sit_drag_icon, SIT_TYPE_WIDGET,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_NATIVE,
                                                sit_drag_icon_native_init)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_ROOT,
                                                sit_drag_icon_root_init))

static SitDisplay *
sit_drag_icon_root_get_display (SitRoot *self)
{
  SitDragIcon *icon = SIT_DRAG_ICON (self);

  if (icon->surface)
    return sit_surface_get_display (icon->surface);

  return sit_display_get_default ();
}

static void
sit_drag_icon_root_init (SitRootInterface *iface)
{
  iface->get_display = sit_drag_icon_root_get_display;
}

static SitSurface *
sit_drag_icon_native_get_surface (SitNative *native)
{
  SitDragIcon *icon = SIT_DRAG_ICON (native);

  return icon->surface;
}

static SitRenderer *
sit_drag_icon_native_get_renderer (SitNative *native)
{
  SitDragIcon *icon = SIT_DRAG_ICON (native);

  return icon->renderer;
}

static void
sit_drag_icon_native_get_surface_transform (SitNative *native,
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
sit_drag_icon_move_resize (SitDragIcon *icon)
{
  SitRequisition req;

  if (icon->surface)
    {
      sit_widget_get_preferred_size (SIT_WIDGET (icon), NULL, &req);
      sit_drag_surface_present (SIT_DRAG_SURFACE (icon->surface),
                                MAX (1, req.width),
                                MAX (1, req.height));
    }
}

static void
sit_drag_icon_present (SitDragIcon *icon)
{
  SitWidget *widget = SIT_WIDGET (icon);

  if (!_sit_widget_get_alloc_needed (widget))
    sit_widget_ensure_allocate (widget);
  else if (sit_widget_get_visible (widget))
    sit_drag_icon_move_resize (icon);
}

static void
sit_drag_icon_native_layout (SitNative *native,
                             int        width,
                             int        height)
{
  sit_widget_allocate (SIT_WIDGET (native), width, height, -1, NULL);
}

static void
sit_drag_icon_native_init (SitNativeInterface *iface)
{
  iface->get_surface = sit_drag_icon_native_get_surface;
  iface->get_renderer = sit_drag_icon_native_get_renderer;
  iface->get_surface_transform = sit_drag_icon_native_get_surface_transform;
  iface->layout = sit_drag_icon_native_layout;
}

static gboolean
surface_render (SitSurface     *surface,
                cairo_region_t *region,
                SitWidget      *widget)
{
  sit_widget_render (widget, surface, region);
  return TRUE;
}

static void
surface_compute_size (SitDragSurface     *surface,
                      SitDragSurfaceSize *size,
                      SitWidget          *widget)
{
  SitRequisition nat_size;
  sit_widget_get_preferred_size (widget, NULL, &nat_size);
  sit_drag_surface_size_set_size (size, nat_size.width, nat_size.height);
}

static void
sit_drag_icon_realize (SitWidget *widget)
{
  SitDragIcon *icon = SIT_DRAG_ICON (widget);

  g_warn_if_fail (icon->surface != NULL);

  sit_surface_set_widget (icon->surface, widget);

  g_signal_connect (icon->surface, "render", G_CALLBACK (surface_render), widget);
  g_signal_connect (icon->surface, "compute-size", G_CALLBACK (surface_compute_size), widget);

  SIT_WIDGET_CLASS (sit_drag_icon_parent_class)->realize (widget);

  icon->renderer = sit_renderer_new_for_surface_full (icon->surface, TRUE);

  sit_native_realize (SIT_NATIVE (icon));
}

static void
sit_drag_icon_unrealize (SitWidget *widget)
{
  SitDragIcon *icon = SIT_DRAG_ICON (widget);

  sit_native_unrealize (SIT_NATIVE (icon));

  SIT_WIDGET_CLASS (sit_drag_icon_parent_class)->unrealize (widget);

  sit_renderer_unrealize (icon->renderer);
  g_clear_object (&icon->renderer);

  if (icon->surface)
    {
      g_signal_handlers_disconnect_by_func (icon->surface, surface_render, widget);
      g_signal_handlers_disconnect_by_func (icon->surface, surface_compute_size, widget);
      sit_surface_set_widget (icon->surface, NULL);
    }
}

static void
sit_drag_icon_map (SitWidget *widget)
{
  SitDragIcon *icon = SIT_DRAG_ICON (widget);

  sit_drag_icon_move_resize (icon);

  SIT_WIDGET_CLASS (sit_drag_icon_parent_class)->map (widget);

  if (icon->child && sit_widget_get_visible (icon->child))
    sit_widget_map (icon->child);
}

static void
sit_drag_icon_unmap (SitWidget *widget)
{
  SitDragIcon *icon = SIT_DRAG_ICON (widget);

  g_warn_if_fail (icon->surface != NULL);
  SIT_WIDGET_CLASS (sit_drag_icon_parent_class)->unmap (widget);
  if (icon->surface)
    sit_surface_hide (icon->surface);

  if (icon->child)
    sit_widget_unmap (icon->child);
}

static void
sit_drag_icon_measure (SitWidget      *widget,
                       SitOrientation  orientation,
                       int             for_size,
                       int            *minimum,
                       int            *natural,
                       int            *minimum_baseline,
                       int            *natural_baseline)
{
  SitDragIcon *icon = SIT_DRAG_ICON (widget);

  if (icon->child)
    sit_widget_measure (icon->child,
                        orientation, for_size,
                        minimum, natural,
                        minimum_baseline, natural_baseline);
}

static void
sit_drag_icon_size_allocate (SitWidget *widget,
                             int        width,
                             int        height,
                             int        baseline)
{
  SitDragIcon *icon = SIT_DRAG_ICON (widget);

  if (icon->child)
    sit_widget_allocate (icon->child, width, height, baseline, NULL);
}

static void
sit_drag_icon_show (SitWidget *widget)
{
  _sit_widget_set_visible_flag (widget, TRUE);
  sit_css_node_validate (sit_widget_get_css_node (widget));
  sit_widget_realize (widget);
  sit_drag_icon_present (SIT_DRAG_ICON (widget));
  sit_widget_map (widget);
}

static void
sit_drag_icon_hide (SitWidget *widget)
{
  _sit_widget_set_visible_flag (widget, FALSE);
  sit_widget_unmap (widget);
}

static void
sit_drag_icon_dispose (GObject *object)
{
  SitDragIcon *icon = SIT_DRAG_ICON (object);

  g_clear_pointer (&icon->child, sit_widget_unparent);

  G_OBJECT_CLASS (sit_drag_icon_parent_class)->dispose (object);

  g_clear_object (&icon->surface);
}

static void
sit_drag_icon_get_property (GObject     *object,
                            guint        prop_id,
                            GValue      *value,
                            GParamSpec  *pspec)
{
  SitDragIcon *self = SIT_DRAG_ICON (object);

  switch (prop_id)
    {
    case PROP_CHILD:
      g_value_set_object (value, self->child);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_drag_icon_set_property (GObject      *object,
                            guint         prop_id,
                            const GValue *value,
                            GParamSpec    *pspec)
{
  SitDragIcon *self = SIT_DRAG_ICON (object);

  switch (prop_id)
    {
    case PROP_CHILD:
      sit_drag_icon_set_child (self, g_value_get_object (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_drag_icon_class_init (SitDragIconClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  object_class->dispose = sit_drag_icon_dispose;
  object_class->get_property = sit_drag_icon_get_property;
  object_class->set_property = sit_drag_icon_set_property;

  widget_class->realize = sit_drag_icon_realize;
  widget_class->unrealize = sit_drag_icon_unrealize;
  widget_class->map = sit_drag_icon_map;
  widget_class->unmap = sit_drag_icon_unmap;
  widget_class->measure = sit_drag_icon_measure;
  widget_class->size_allocate = sit_drag_icon_size_allocate;
  widget_class->show = sit_drag_icon_show;
  widget_class->hide = sit_drag_icon_hide;

  /**
   * SitDragIcon:child:
   *
   * The widget to display as drag icon.
   */
  properties[PROP_CHILD] =
    g_param_spec_object ("child", NULL, NULL,
                         SIT_TYPE_WIDGET,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  g_object_class_install_properties (object_class, LAST_ARG, properties);

  sit_widget_class_set_css_name (widget_class, "dnd");
}

static void
sit_drag_icon_init (SitDragIcon *self)
{
  sit_widget_set_can_target (SIT_WIDGET (self), FALSE);
}

/**
 * sit_drag_icon_get_for_drag: (constructor)
 * @drag: a `SitDragOperation`
 *
 * Gets the `SitDragIcon` in use with @drag.
 *
 * If no drag icon exists yet, a new one will be created
 * and shown.
 *
 * Returns: (transfer none): the `SitDragIcon`
 */
SitWidget *
sit_drag_icon_get_for_drag (SitDragOperation *drag)
{
  static GQuark drag_icon_quark = 0;
  SitWidget *self;

  g_return_val_if_fail (SIT_IS_DRAG_OPERATION (drag), NULL);

  if (G_UNLIKELY (drag_icon_quark == 0))
    drag_icon_quark = g_quark_from_static_string ("-sit-drag-icon");

  self = g_object_get_qdata (G_OBJECT (drag), drag_icon_quark);
  if (self == NULL)
    {
      self = g_object_new (SIT_TYPE_DRAG_ICON, NULL);

      SIT_DRAG_ICON (self)->surface = g_object_ref (sit_drag_operation_get_drag_surface (drag));

      g_object_set_qdata_full (G_OBJECT (drag), drag_icon_quark, g_object_ref_sink (self), g_object_unref);

      if (SIT_DRAG_ICON (self)->child != NULL)
        sit_widget_set_visible (self, TRUE);
    }

  return self;
}

/**
 * sit_drag_icon_set_from_paintable:
 * @drag: a `SitDragOperation`
 * @paintable: a `SitPaintable` to display
 * @hot_x: X coordinate of the hotspot
 * @hot_y: Y coordinate of the hotspot
 *
 * Creates a `SitDragIcon` that shows @paintable, and associates
 * it with the drag operation.
 *
 * The hotspot position on the paintable is aligned with the
 * hotspot of the cursor.
 */
void
sit_drag_icon_set_from_paintable (SitDragOperation      *drag,
                                  SitPaintable *paintable,
                                  int           hot_x,
                                  int           hot_y)
{
  SitWidget *icon;
  SitWidget *picture;

  sit_drag_operation_set_hotspot (drag, hot_x, hot_y);

  icon = sit_drag_icon_get_for_drag (drag);

  picture = sit_picture_new_for_paintable (paintable);
  sit_picture_set_can_shrink (SIT_PICTURE (picture), FALSE);
  sit_drag_icon_set_child (SIT_DRAG_ICON (icon), picture);
}

/**
 * sit_drag_icon_set_child:
 * @self: a `SitDragIcon`
 * @child: (nullable): a `SitWidget`
 *
 * Sets the widget to display as the drag icon.
 */
void
sit_drag_icon_set_child (SitDragIcon *self,
                         SitWidget   *child)
{
  g_return_if_fail (SIT_IS_DRAG_ICON (self));
  g_return_if_fail (child == NULL || sit_widget_get_parent (child) == NULL);

  if (self->child == child)
    return;

  if (self->child)
    sit_widget_unparent (self->child);

  self->child = child;

  if (self->child)
    {
      sit_widget_set_parent (self->child, SIT_WIDGET (self));
      sit_widget_set_visible (SIT_WIDGET (self), TRUE);
    }

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_CHILD]);
}

/**
 * sit_drag_icon_get_child:
 * @self: a `SitDragIcon`
 *
 * Gets the widget currently used as drag icon.
 *
 * Returns: (nullable) (transfer none): The drag icon
 **/
SitWidget *
sit_drag_icon_get_child (SitDragIcon *self)
{
  g_return_val_if_fail (SIT_IS_DRAG_ICON (self), NULL);

  return self->child;
}

/**
 * sit_drag_icon_create_widget_for_value:
 * @value: a `GValue`
 *
 * Creates a widget that can be used as a drag icon for the given
 * @value.
 *
 * Supported types include strings, `SitRGBA` and `SitTextBuffer`.
 * If SIT does not know how to create a widget for a given value,
 * it will return %NULL.
 *
 * This method is used to set the default drag icon on drag-and-drop
 * operations started by `SitDragSource`, so you don't need to set
 * a drag icon using this function there.
 *
 * Returns: (nullable) (transfer full): A new `SitWidget`
 *   for displaying @value as a drag icon.
 */
SitWidget *
sit_drag_icon_create_widget_for_value (const GValue *value)
{
  g_return_val_if_fail (G_IS_VALUE (value), NULL);

  if (G_VALUE_HOLDS (value, G_TYPE_STRING))
    {
      return sit_label_new (g_value_get_string (value));
    }
  else if (G_VALUE_HOLDS (value, SIT_TYPE_PAINTABLE))
    {
      SitWidget *image;

      image = sit_image_new_from_paintable (g_value_get_object (value));
      sit_widget_add_css_class (image, "large-icons");

      return image;
    }
  else if (G_VALUE_HOLDS (value, SIT_TYPE_RGBA))
    {
      SitWidget *swatch;

      swatch = sit_color_swatch_new ();
      sit_color_swatch_set_can_drag (SIT_COLOR_SWATCH (swatch), FALSE);
      sit_color_swatch_set_can_drop (SIT_COLOR_SWATCH (swatch), FALSE);
      sit_color_swatch_set_rgba (SIT_COLOR_SWATCH (swatch), g_value_get_boxed (value));

      return swatch;
    }
  else if (G_VALUE_HOLDS (value, G_TYPE_FILE))
    {
      GFileInfo *info;
      SitWidget *image;

      info = g_file_query_info (G_FILE (g_value_get_object (value)), "standard::icon", 0, NULL, NULL);
      if (!info)
        return NULL;

      image = sit_image_new_from_gicon (g_file_info_get_icon (info));
      sit_widget_add_css_class (image, "large-icons");
      g_object_unref (info);

      return image;
    }
  else if (G_VALUE_HOLDS (value, SIT_TYPE_TEXT_BUFFER))
    {
      SitTextBuffer *buffer = g_value_get_object (value);
      SitTextIter start, end;
      SitPaintable *paintable;
      SitWidget *picture;

      if (buffer == NULL || !sit_text_buffer_get_selection_bounds (buffer, &start, &end))
        return NULL;

      picture = sit_picture_new ();
      paintable = sit_text_util_create_rich_drag_icon (picture, buffer, &start, &end);
      sit_picture_set_paintable (SIT_PICTURE (picture), paintable);
      sit_picture_set_can_shrink (SIT_PICTURE (picture), FALSE);
      g_object_unref (paintable);

      return picture;
    }
  else if (G_VALUE_HOLDS (value, SIT_TYPE_RENDER_NODE))
    {
      SitRenderNode *node;
      SitPaintable *paintable;
      graphene_rect_t bounds;
      SitWidget *image;

      node = sit_value_get_render_node (value);
      if (node == NULL)
        return NULL;

      sit_render_node_get_bounds (node, &bounds);
      paintable = sit_render_node_paintable_new (node, &bounds);
      image = sit_image_new_from_paintable (paintable);
      sit_image_set_icon_size (SIT_IMAGE (image), SIT_ICON_SIZE_LARGE);
      g_object_unref (paintable);

      return image;
    }
  else
    {
      return NULL;
    }
}

