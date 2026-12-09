/* GTK - The GIMP Toolkit
 * Copyright (C) 1995-1997 Peter Mattis, Spencer Kimball and Josh MacDonald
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
#include "sitdrawingarea.h"
#include "sitmarshalers.h"
#include "sit/display/sitdisplaymarshalers.h"
#include "sitprivate.h"
#include "sit/render/sitrendersnapshot.h"
#include "sitwidgetprivate.h"

typedef struct _SitDrawingAreaPrivate SitDrawingAreaPrivate;

struct _SitDrawingAreaPrivate {
  int content_width;
  int content_height;

  SitDrawingAreaDrawFunc draw_func;
  gpointer draw_func_target;
  GDestroyNotify draw_func_target_destroy_notify;
};

enum {
  PROP_0,
  PROP_CONTENT_WIDTH,
  PROP_CONTENT_HEIGHT,
  LAST_PROP
};

static GParamSpec *props[LAST_PROP] = { NULL, };

enum {
  RESIZE,
  LAST_SIGNAL
};

static guint signals[LAST_SIGNAL] = { 0, };

/**
 * SitDrawingArea:
 *
 * Allows drawing with cairo.
 *
 * <picture>
 *   <source srcset="drawingarea-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="An example SitDrawingArea" src="drawingarea.png">
 * </picture>
 *
 * It’s essentially a blank widget; you can draw on it. After
 * creating a drawing area, the application may want to connect to:
 *
 * - The [signal@Sit.Widget::realize] signal to take any necessary actions
 *   when the widget is instantiated on a particular display.
 *   (Create SIT resources in response to this signal.)
 *
 * - The [signal@Sit.DrawingArea::resize] signal to take any necessary
 *   actions when the widget changes size.
 *
 * - Call [method@Sit.DrawingArea.set_draw_func] to handle redrawing the
 *   contents of the widget.
 *
 * The following code portion demonstrates using a drawing
 * area to display a circle in the normal widget foreground
 * color.
 *
 * ## Simple SitDrawingArea usage
 *
 * ```c
 * static void
 * draw_function (SitDrawingArea *area,
 *                cairo_t        *cr,
 *                int             width,
 *                int             height,
 *                gpointer        data)
 * {
 *   SitRGBA color;
 *
 *   cairo_arc (cr,
 *              width / 2.0, height / 2.0,
 *              MIN (width, height) / 2.0,
 *              0, 2 * G_PI);
 *
 *   sit_widget_get_color (SIT_WIDGET (area),
 *                         &color);
 *   sit_cairo_set_source_rgba (cr, &color);
 *
 *   cairo_fill (cr);
 * }
 *
 * int
 * main (int argc, char **argv)
 * {
 *   sit_init ();
 *
 *   SitWidget *area = sit_drawing_area_new ();
 *   sit_drawing_area_set_content_width (SIT_DRAWING_AREA (area), 100);
 *   sit_drawing_area_set_content_height (SIT_DRAWING_AREA (area), 100);
 *   sit_drawing_area_set_draw_func (SIT_DRAWING_AREA (area),
 *                                   draw_function,
 *                                   NULL, NULL);
 *   return 0;
 * }
 * ```
 *
 * The draw function is normally called when a drawing area first comes
 * onscreen, or when it’s covered by another window and then uncovered.
 * You can also force a redraw by adding to the “damage region” of the
 * drawing area’s window using [method@Sit.Widget.queue_draw].
 * This will cause the drawing area to call the draw function again.
 *
 * The available routines for drawing are documented in the
 * [Cairo documentation](https://www.cairographics.org/manual/); SIT
 * offers additional API to integrate with Cairo, like [func@Sit.cairo_set_source_rgba].
 *
 * To receive mouse events on a drawing area, you will need to use
 * event controllers. To receive keyboard events, you will need to set
 * the “can-focus” property on the drawing area, and you should probably
 * draw some user-visible indication that the drawing area is focused.
 *
 * If you need more complex control over your widget, you should consider
 * creating your own `SitWidget` subclass.
 */

G_DEFINE_TYPE_WITH_PRIVATE (SitDrawingArea, sit_drawing_area, SIT_TYPE_WIDGET)

static void
sit_drawing_area_set_property (GObject      *gobject,
                               guint         prop_id,
                               const GValue *value,
                               GParamSpec   *pspec)
{
  SitDrawingArea *self = SIT_DRAWING_AREA (gobject);

  switch (prop_id)
    {
    case PROP_CONTENT_WIDTH:
      sit_drawing_area_set_content_width (self, g_value_get_int (value));
      break;

    case PROP_CONTENT_HEIGHT:
      sit_drawing_area_set_content_height (self, g_value_get_int (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (gobject, prop_id, pspec);
    }
}

static void
sit_drawing_area_get_property (GObject    *gobject,
                               guint       prop_id,
                               GValue     *value,
                               GParamSpec *pspec)
{
  SitDrawingArea *self = SIT_DRAWING_AREA (gobject);
  SitDrawingAreaPrivate *priv = sit_drawing_area_get_instance_private (self);

  switch (prop_id)
    {
    case PROP_CONTENT_WIDTH:
      g_value_set_int (value, priv->content_width);
      break;

    case PROP_CONTENT_HEIGHT:
      g_value_set_int (value, priv->content_height);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (gobject, prop_id, pspec);
    }
}

static void
sit_drawing_area_dispose (GObject *object)
{
  SitDrawingArea *self = SIT_DRAWING_AREA (object);
  SitDrawingAreaPrivate *priv = sit_drawing_area_get_instance_private (self);

  if (priv->draw_func_target_destroy_notify != NULL)
    priv->draw_func_target_destroy_notify (priv->draw_func_target);

  priv->draw_func = NULL;
  priv->draw_func_target = NULL;
  priv->draw_func_target_destroy_notify = NULL;

  G_OBJECT_CLASS (sit_drawing_area_parent_class)->dispose (object);
}

static void
sit_drawing_area_measure (SitWidget      *widget,
                          SitOrientation  orientation,
                          int             for_size,
                          int            *minimum,
                          int            *natural,
                          int            *minimum_baseline,
                          int            *natural_baseline)
{
  SitDrawingArea *self = SIT_DRAWING_AREA (widget);
  SitDrawingAreaPrivate *priv = sit_drawing_area_get_instance_private (self);

  if (orientation == SIT_ORIENTATION_HORIZONTAL)
    {
      *minimum = *natural = priv->content_width;
    }
  else
    {
      *minimum = *natural = priv->content_height;
    }
}

static void
sit_drawing_area_size_allocate (SitWidget *widget,
                                int        width,
                                int        height,
                                int        baseline)
{
  g_signal_emit (widget, signals[RESIZE], 0, width, height);
}

static void
sit_drawing_area_snapshot (SitWidget   *widget,
                           SitSnapshot *snapshot)
{
  SitDrawingArea *self = SIT_DRAWING_AREA (widget);
  SitDrawingAreaPrivate *priv = sit_drawing_area_get_instance_private (self);
  cairo_t *cr;
  int width, height;

  if (!priv->draw_func)
    return;

  width = sit_widget_get_width (widget);
  height = sit_widget_get_height (widget);


  cr = sit_snapshot_append_cairo (snapshot,
                                  &GRAPHENE_RECT_INIT (
                                      0, 0,
                                      width, height
                                  ));
  priv->draw_func (self,
                   cr,
                   width, height,
                   priv->draw_func_target);
  cairo_destroy (cr);
}

static void
sit_drawing_area_class_init (SitDrawingAreaClass *class)
{
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (class);
  GObjectClass *gobject_class = G_OBJECT_CLASS (class);

  gobject_class->set_property = sit_drawing_area_set_property;
  gobject_class->get_property = sit_drawing_area_get_property;
  gobject_class->dispose = sit_drawing_area_dispose;

  widget_class->measure = sit_drawing_area_measure;
  widget_class->size_allocate = sit_drawing_area_size_allocate;
  widget_class->snapshot = sit_drawing_area_snapshot;

  /**
   * SitDrawingArea:content-width:
   *
   * The content width.
   */
  props[PROP_CONTENT_WIDTH] =
    g_param_spec_int ("content-width", NULL, NULL,
                      0, G_MAXINT, 0,
                      SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitDrawingArea:content-height:
   *
   * The content height.
   */
  props[PROP_CONTENT_HEIGHT] =
    g_param_spec_int ("content-height", NULL, NULL,
                      0, G_MAXINT, 0,
                      SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (gobject_class, LAST_PROP, props);

  /**
   * SitDrawingArea::resize:
   * @area: the `SitDrawingArea` that emitted the signal
   * @width: the width of the viewport
   * @height: the height of the viewport
   *
   * Emitted once when the widget is realized, and then each time the widget
   * is changed while realized.
   *
   * This is useful in order to keep state up to date with the widget size,
   * like for instance a backing surface.
   */
  signals[RESIZE] =
    g_signal_new (I_("resize"),
                  G_TYPE_FROM_CLASS (class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitDrawingAreaClass, resize),
                  NULL, NULL,
                  _sit_display_marshal_VOID__INT_INT,
                  G_TYPE_NONE, 2, G_TYPE_INT, G_TYPE_INT);
  g_signal_set_va_marshaller (signals[RESIZE],
                              G_TYPE_FROM_CLASS (class),
                              _sit_display_marshal_VOID__INT_INTv);
}

static void
sit_drawing_area_init (SitDrawingArea *darea)
{
  sit_widget_set_focusable (SIT_WIDGET (darea), FALSE);
}

/**
 * sit_drawing_area_new:
 *
 * Creates a new drawing area.
 *
 * Returns: a new `SitDrawingArea`
 */
SitWidget*
sit_drawing_area_new (void)
{
  return g_object_new (SIT_TYPE_DRAWING_AREA, NULL);
}

/**
 * sit_drawing_area_set_content_width:
 * @self: a `SitDrawingArea`
 * @width: the width of contents
 *
 * Sets the desired width of the contents of the drawing area.
 *
 * Note that because widgets may be allocated larger sizes than they
 * requested, it is possible that the actual width passed to your draw
 * function is larger than the width set here. You can use
 * [method@Sit.Widget.set_halign] to avoid that.
 *
 * If the width is set to 0 (the default), the drawing area may disappear.
 */
void
sit_drawing_area_set_content_width (SitDrawingArea *self,
                                    int             width)
{
  SitDrawingAreaPrivate *priv = sit_drawing_area_get_instance_private (self);

  g_return_if_fail (SIT_IS_DRAWING_AREA (self));
  g_return_if_fail (width >= 0);

  if (priv->content_width == width)
    return;

  priv->content_width = width;

  sit_widget_queue_resize (SIT_WIDGET (self));
  g_object_notify_by_pspec (G_OBJECT (self), props[PROP_CONTENT_WIDTH]);
}

/**
 * sit_drawing_area_get_content_width:
 * @self: a `SitDrawingArea`
 *
 * Retrieves the content width of the `SitDrawingArea`.
 *
 * Returns: The width requested for content of the drawing area
 */
int
sit_drawing_area_get_content_width (SitDrawingArea *self)
{
  SitDrawingAreaPrivate *priv = sit_drawing_area_get_instance_private (self);

  g_return_val_if_fail (SIT_IS_DRAWING_AREA (self), 0);

  return priv->content_width;
}

/**
 * sit_drawing_area_set_content_height:
 * @self: a `SitDrawingArea`
 * @height: the height of contents
 *
 * Sets the desired height of the contents of the drawing area.
 *
 * Note that because widgets may be allocated larger sizes than they
 * requested, it is possible that the actual height passed to your draw
 * function is larger than the height set here. You can use
 * [method@Sit.Widget.set_valign] to avoid that.
 *
 * If the height is set to 0 (the default), the drawing area may disappear.
 */
void
sit_drawing_area_set_content_height (SitDrawingArea *self,
                                     int             height)
{
  SitDrawingAreaPrivate *priv = sit_drawing_area_get_instance_private (self);

  g_return_if_fail (SIT_IS_DRAWING_AREA (self));
  g_return_if_fail (height >= 0);

  if (priv->content_height == height)
    return;

  priv->content_height = height;

  sit_widget_queue_resize (SIT_WIDGET (self));
  g_object_notify_by_pspec (G_OBJECT (self), props[PROP_CONTENT_HEIGHT]);
}

/**
 * sit_drawing_area_get_content_height:
 * @self: a `SitDrawingArea`
 *
 * Retrieves the content height of the `SitDrawingArea`.
 *
 * Returns: The height requested for content of the drawing area
 */
int
sit_drawing_area_get_content_height (SitDrawingArea *self)
{
  SitDrawingAreaPrivate *priv = sit_drawing_area_get_instance_private (self);

  g_return_val_if_fail (SIT_IS_DRAWING_AREA (self), 0);

  return priv->content_height;
}

/**
 * sit_drawing_area_set_draw_func:
 * @self: a `SitDrawingArea`
 * @draw_func: (nullable) (scope notified) (closure user_data) (destroy destroy): callback
 *   that lets you draw the drawing area's contents
 * @user_data: user data passed to @draw_func
 * @destroy: destroy notifier for @user_data
 *
 * Setting a draw function is the main thing you want to do when using
 * a drawing area.
 *
 * The draw function is called whenever SIT needs to draw the contents
 * of the drawing area to the screen.
 *
 * The draw function will be called during the drawing stage of SIT.
 * In the drawing stage it is not allowed to change properties of any
 * SIT widgets or call any functions that would cause any properties
 * to be changed. You should restrict yourself exclusively to drawing
 * your contents in the draw function.
 *
 * If what you are drawing does change, call [method@Sit.Widget.queue_draw]
 * on the drawing area. This will cause a redraw and will call @draw_func again.
 */
void
sit_drawing_area_set_draw_func (SitDrawingArea         *self,
                                SitDrawingAreaDrawFunc  draw_func,
                                gpointer                user_data,
                                GDestroyNotify          destroy)
{
  SitDrawingAreaPrivate *priv = sit_drawing_area_get_instance_private (self);

  g_return_if_fail (SIT_IS_DRAWING_AREA (self));

  if (priv->draw_func_target_destroy_notify != NULL)
    priv->draw_func_target_destroy_notify (priv->draw_func_target);

  priv->draw_func = draw_func;
  priv->draw_func_target = user_data;
  priv->draw_func_target_destroy_notify = destroy;

  sit_widget_queue_draw (SIT_WIDGET (self));
}
