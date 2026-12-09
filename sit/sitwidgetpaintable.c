/*
 * Copyright © 2018 Benjamin Otte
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
 * Authors: Benjamin Otte <otte@gnome.org>
 */

#include "config.h"

#include "sitwidgetpaintableprivate.h"

#include "sit/render/sitrendersnapshot.h"
#include "sit/render/sitrendernodepaintableprivate.h"
#include "sitwidgetprivate.h"
#include "sitprivate.h"

/**
 * SitWidgetPaintable:
 *
 * A `SitPaintable` that displays the contents of a widget.
 *
 * `SitWidgetPaintable` will also take care of the widget not being in a
 * state where it can be drawn (like when it isn't shown) and just draw
 * nothing or where it does not have a size (like when it is hidden) and
 * report no size in that case.
 *
 * Of course, `SitWidgetPaintable` allows you to monitor widgets for size
 * changes by emitting the [signal@Sit.Paintable::invalidate-size] signal
 * whenever the size of the widget changes as well as for visual changes by
 * emitting the [signal@Sit.Paintable::invalidate-contents] signal whenever
 * the widget changes.
 *
 * You can use a `SitWidgetPaintable` everywhere a `SitPaintable` is allowed,
 * including using it on a `SitPicture` (or one of its parents) that it was
 * set on itself via sit_picture_set_paintable(). The paintable will take care
 * of recursion when this happens. If you do this however, ensure that the
 * [property@Sit.Picture:can-shrink] property is set to %TRUE or you might
 * end up with an infinitely growing widget.
 */
struct _SitWidgetPaintable
{
  GObject parent_instance;

  SitWidget *widget;
  guint snapshot_count;

  guint         pending_update_cb;      /* the idle source that updates the valid image to be the new current image */

  SitPaintable *current_image;          /* the image that we are presenting */
  SitPaintable *pending_image;          /* the image that we should be presenting */
};

struct _SitWidgetPaintableClass
{
  GObjectClass parent_class;
};

enum {
  PROP_0,
  PROP_WIDGET,

  N_PROPS,
};

static GParamSpec *properties[N_PROPS] = { NULL, };

static void
sit_widget_paintable_paintable_snapshot (SitPaintable *paintable,
                                         SitSnapshotBase  *snapshot,
                                         double        width,
                                         double        height)
{
  SitWidgetPaintable *self = SIT_WIDGET_PAINTABLE (paintable);

  if (self->snapshot_count > 4)
    return;
  else if (self->snapshot_count > 0)
    {
      graphene_rect_t bounds;

      sit_snapshot_push_clip (snapshot,
                              &GRAPHENE_RECT_INIT(0, 0, width, height));

      if (sit_widget_compute_bounds (self->widget, self->widget, &bounds))
        {
          sit_snapshot_scale (snapshot, width / bounds.size.width, height / bounds.size.height);
          sit_snapshot_translate (snapshot, &bounds.origin);
        }

      sit_widget_snapshot (self->widget, snapshot);

      sit_snapshot_pop (snapshot);
    }
  else
    {
      sit_paintable_snapshot (self->current_image, snapshot, width, height);
    }
}

static SitPaintable *
sit_widget_paintable_paintable_get_current_image (SitPaintable *paintable)
{
  SitWidgetPaintable *self = SIT_WIDGET_PAINTABLE (paintable);

  return g_object_ref (self->current_image);
}

static int
sit_widget_paintable_paintable_get_intrinsic_width (SitPaintable *paintable)
{
  SitWidgetPaintable *self = SIT_WIDGET_PAINTABLE (paintable);

  return sit_paintable_get_intrinsic_width (self->current_image);
}

static int
sit_widget_paintable_paintable_get_intrinsic_height (SitPaintable *paintable)
{
  SitWidgetPaintable *self = SIT_WIDGET_PAINTABLE (paintable);

  return sit_paintable_get_intrinsic_height (self->current_image);
}

static void
sit_widget_paintable_paintable_init (SitPaintableInterface *iface)
{
  iface->snapshot = sit_widget_paintable_paintable_snapshot;
  iface->get_current_image = sit_widget_paintable_paintable_get_current_image;
  iface->get_intrinsic_width = sit_widget_paintable_paintable_get_intrinsic_width;
  iface->get_intrinsic_height = sit_widget_paintable_paintable_get_intrinsic_height;
}

G_DEFINE_TYPE_EXTENDED (SitWidgetPaintable, sit_widget_paintable, G_TYPE_OBJECT, 0,
                        G_IMPLEMENT_INTERFACE (SIT_TYPE_PAINTABLE,
                                               sit_widget_paintable_paintable_init))

static void
sit_widget_paintable_set_property (GObject      *object,
                                   guint         prop_id,
                                   const GValue *value,
                                   GParamSpec   *pspec)

{
  SitWidgetPaintable *self = SIT_WIDGET_PAINTABLE (object);

  switch (prop_id)
    {
    case PROP_WIDGET:
      sit_widget_paintable_set_widget (self, g_value_get_object (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_widget_paintable_get_property (GObject    *object,
                                   guint       prop_id,
                                   GValue     *value,
                                   GParamSpec *pspec)
{
  SitWidgetPaintable *self = SIT_WIDGET_PAINTABLE (object);

  switch (prop_id)
    {
    case PROP_WIDGET:
      g_value_set_object (value, self->widget);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_widget_paintable_unset_widget (SitWidgetPaintable *self)
{
  if (self->widget == NULL)
    return;

  self->widget->priv->paintables = g_slist_remove (self->widget->priv->paintables,
                                                   self);

  self->widget = NULL;

  g_clear_object (&self->pending_image);
  if (self->pending_update_cb)
    {
      g_source_remove (self->pending_update_cb);
      self->pending_update_cb = 0;
    }
}

static void
sit_widget_paintable_dispose (GObject *object)
{
  SitWidgetPaintable *self = SIT_WIDGET_PAINTABLE (object);

  sit_widget_paintable_unset_widget (self);

  G_OBJECT_CLASS (sit_widget_paintable_parent_class)->dispose (object);
}

static void
sit_widget_paintable_finalize (GObject *object)
{
  SitWidgetPaintable *self = SIT_WIDGET_PAINTABLE (object);

  g_object_unref (self->current_image);

  G_OBJECT_CLASS (sit_widget_paintable_parent_class)->finalize (object);
}

static void
sit_widget_paintable_class_init (SitWidgetPaintableClass *klass)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);

  gobject_class->get_property = sit_widget_paintable_get_property;
  gobject_class->set_property = sit_widget_paintable_set_property;
  gobject_class->dispose = sit_widget_paintable_dispose;
  gobject_class->finalize = sit_widget_paintable_finalize;

  /**
   * SitWidgetPaintable:widget:
   *
   * The observed widget or %NULL if none.
   */
  properties[PROP_WIDGET] =
    g_param_spec_object ("widget", NULL, NULL,
                         SIT_TYPE_WIDGET,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  g_object_class_install_properties (gobject_class, N_PROPS, properties);
}

static void
sit_widget_paintable_init (SitWidgetPaintable *self)
{
  self->current_image = sit_paintable_new_empty (0, 0);
}

/**
 * sit_widget_paintable_new:
 * @widget: (nullable) (transfer none): a `SitWidget`
 *
 * Creates a new widget paintable observing the given widget.
 *
 * Returns: (transfer full) (type SitWidgetPaintable): a new `SitWidgetPaintable`
 */
SitPaintable *
sit_widget_paintable_new (SitWidget *widget)
{
  g_return_val_if_fail (widget == NULL || SIT_IS_WIDGET (widget), NULL);

  return g_object_new (SIT_TYPE_WIDGET_PAINTABLE,
                       "widget", widget,
                       NULL);
}

static SitPaintable *
sit_widget_paintable_snapshot_widget (SitWidgetPaintable *self)
{
  graphene_rect_t bounds;
  SitRenderNode *node;
  SitPaintable *paintable;

  if (self->widget == NULL)
    return sit_paintable_new_empty (0, 0);

  if (!sit_widget_compute_bounds (self->widget, self->widget, &bounds))
    return sit_paintable_new_empty (0, 0);

  node = _sit_widget_get_visual_node (self->widget);
  if (node == NULL)
    return sit_paintable_new_empty (bounds.size.width, bounds.size.height);

  paintable = sit_render_node_paintable_new (node, &bounds);
  sit_render_node_unref (node);
  return paintable;
}

/**
 * sit_widget_paintable_get_widget:
 * @self: a `SitWidgetPaintable`
 *
 * Returns the widget that is observed or %NULL if none.
 *
 * Returns: (transfer none) (nullable): the observed widget.
 */
SitWidget *
sit_widget_paintable_get_widget (SitWidgetPaintable *self)
{
  g_return_val_if_fail (SIT_IS_WIDGET_PAINTABLE (self), NULL);

  return self->widget;
}

/**
 * sit_widget_paintable_set_widget:
 * @self: a `SitWidgetPaintable`
 * @widget: (nullable): the widget to observe
 *
 * Sets the widget that should be observed.
 */
void
sit_widget_paintable_set_widget (SitWidgetPaintable *self,
                                 SitWidget          *widget)
{

  g_return_if_fail (SIT_IS_WIDGET_PAINTABLE (self));
  g_return_if_fail (widget == NULL || SIT_IS_WIDGET (widget));

  if (self->widget == widget)
    return;

  sit_widget_paintable_unset_widget (self);

  /* We do not ref the widget to not cause ref cycles when a widget
   * is told to observe itself or one of its parent.
   */
  self->widget = widget;

  if (widget)
    widget->priv->paintables = g_slist_prepend (widget->priv->paintables, self);

  g_object_unref (self->current_image);
  self->current_image = sit_widget_paintable_snapshot_widget (self);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_WIDGET]);
  sit_paintable_invalidate_size (SIT_PAINTABLE (self));
  sit_paintable_invalidate_contents (SIT_PAINTABLE (self));
}

static gboolean
sit_widget_paintable_update_func (gpointer data)
{
  SitWidgetPaintable *self = data;
  SitPaintable *old_image;

  if (self->current_image != self->pending_image)
    {
      old_image = self->current_image;
      self->current_image = self->pending_image;
      self->pending_image = NULL;
      self->pending_update_cb = 0;

      if (sit_paintable_get_intrinsic_width (self->current_image) != sit_paintable_get_intrinsic_width (old_image) ||
          sit_paintable_get_intrinsic_height (self->current_image) != sit_paintable_get_intrinsic_height (old_image))
        sit_paintable_invalidate_size (SIT_PAINTABLE (self));

      g_object_unref (old_image);

      sit_paintable_invalidate_contents (SIT_PAINTABLE (self));
    }
  else
    {
      g_clear_object (&self->pending_image);
      self->pending_update_cb = 0;
    }

  return G_SOURCE_REMOVE;
}

void
sit_widget_paintable_update_image (SitWidgetPaintable *self)
{
  SitPaintable *pending_image;

  if (self->pending_update_cb == 0)
    {
      self->pending_update_cb = g_idle_add_full (G_PRIORITY_HIGH,
                                                 sit_widget_paintable_update_func,
                                                 self,
                                                 NULL);
      sit_source_set_static_name_by_id (self->pending_update_cb, "[sit] sit_widget_paintable_update_func");
    }

  pending_image = sit_widget_paintable_snapshot_widget (self);
  g_set_object (&self->pending_image, pending_image);
  g_object_unref (pending_image);
}

void
sit_widget_paintable_push_snapshot_count (SitWidgetPaintable *self)
{
  self->snapshot_count++;
}

void
sit_widget_paintable_pop_snapshot_count (SitWidgetPaintable *self)
{
  self->snapshot_count--;
}
