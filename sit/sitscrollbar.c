/* GTK - The GIMP Toolkit
 * Copyright (C) 1995-1997 Peter Mattis, Spencer Kimball and Josh MacDonald
 * Copyright (C) 2001 Red Hat, Inc.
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
 * GTK+ at ftp://ftp.gtk.org/pub/gtk/.
 */

#include "config.h"

#include "sitscrollbar.h"
#include "sitrange.h"

#include "sitaccessiblerange.h"
#include "sitadjustment.h"
#include "sitorientable.h"
#include "sitprivate.h"
#include "sitwidgetprivate.h"
#include "sitboxlayout.h"


/**
 * SitScrollbar:
 *
 * Shows a horizontal or vertical scrollbar.
 *
 * <picture>
 *   <source srcset="scrollbar-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="An example SitScrollbar" src="scrollbar.png">
 * </picture>
 *
 * Its position and movement are controlled by the adjustment that is passed to
 * or created by [ctor@Sit.Scrollbar.new]. See [class@Sit.Adjustment] for more
 * details. The [property@Sit.Adjustment:value] field sets the position of the
 * thumb and must be between [property@Sit.Adjustment:lower] and
 * [property@Sit.Adjustment:upper] - [property@Sit.Adjustment:page-size].
 * The [property@Sit.Adjustment:page-size] represents the size of the visible
 * scrollable area.
 *
 * The fields [property@Sit.Adjustment:step-increment] and
 * [property@Sit.Adjustment:page-increment] fields are added to or subtracted
 * from the [property@Sit.Adjustment:value] when the user asks to move by a step
 * (using e.g. the cursor arrow keys) or by a page (using e.g. the Page Down/Up
 * keys).
 *
 * # CSS nodes
 *
 * ```
 * scrollbar
 * ╰── range[.fine-tune]
 *     ╰── trough
 *         ╰── slider
 * ```
 *
 * `SitScrollbar` has a main CSS node with name scrollbar and a subnode for its
 * contents. The main node gets the .horizontal or .vertical style classes applied,
 * depending on the scrollbar's orientation.
 *
 * The range node gets the style class .fine-tune added when the scrollbar is
 * in 'fine-tuning' mode.
 *
 * Other style classes that may be added to scrollbars inside
 * [class@Sit.ScrolledWindow] include the positional classes (.left, .right,
 * .top, .bottom) and style classes related to overlay scrolling (.overlay-indicator,
 * .dragging, .hovering).
 *
 * # Accessibility
 *
 * `SitScrollbar` uses the [enum@Sit.AccessibleRole.scrollbar] role.
 */

typedef struct _SitScrollbarClass   SitScrollbarClass;

struct _SitScrollbar
{
  SitWidget parent_instance;
};

struct _SitScrollbarClass
{
  SitWidgetClass parent_class;
};

typedef struct {
  SitOrientation orientation;
  SitWidget *range;
} SitScrollbarPrivate;

enum {
  PROP_0,
  PROP_ADJUSTMENT,

  PROP_ORIENTATION,
  LAST_PROP = PROP_ORIENTATION
};

static void sit_scrollbar_accessible_range_init (SitAccessibleRangeInterface *iface);

G_DEFINE_TYPE_WITH_CODE (SitScrollbar, sit_scrollbar, SIT_TYPE_WIDGET,
                         G_ADD_PRIVATE (SitScrollbar)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_ORIENTABLE, NULL)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_ACCESSIBLE_RANGE, 
                         sit_scrollbar_accessible_range_init))

static GParamSpec *props[LAST_PROP] = { NULL, };

static gboolean
accessible_range_set_current_value (SitAccessibleRange *range,
                                    double              value)
{
  SitScrollbar *self = SIT_SCROLLBAR (range);
  SitAdjustment *adjustment = sit_scrollbar_get_adjustment (self);

  if (adjustment)
    {
      sit_adjustment_set_value (adjustment, value);
      return TRUE;
    }

  return FALSE;
}

static void
sit_scrollbar_accessible_range_init (SitAccessibleRangeInterface *iface)
{
  iface->set_current_value = accessible_range_set_current_value;
}

static void
sit_scrollbar_get_property (GObject    *object,
                            guint       property_id,
                            GValue     *value,
                            GParamSpec *pspec)
{
  SitScrollbar *self = SIT_SCROLLBAR (object);
  SitScrollbarPrivate *priv = sit_scrollbar_get_instance_private (self);

  switch (property_id)
   {
    case PROP_ADJUSTMENT:
      g_value_set_object (value, sit_scrollbar_get_adjustment (self));
      break;
    case PROP_ORIENTATION:
      g_value_set_enum (value, priv->orientation);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
sit_scrollbar_set_property (GObject      *object,
                            guint         property_id,
                            const GValue *value,
                            GParamSpec   *pspec)
{
  SitScrollbar *self = SIT_SCROLLBAR (object);
  SitScrollbarPrivate *priv = sit_scrollbar_get_instance_private (self);

  switch (property_id)
    {
    case PROP_ADJUSTMENT:
      sit_scrollbar_set_adjustment (self, g_value_get_object (value));
      break;
    case PROP_ORIENTATION:
      {
        SitOrientation orientation = g_value_get_enum (value);

        if (orientation != priv->orientation)
          {
            SitLayoutManager *layout = sit_widget_get_layout_manager (SIT_WIDGET (self));
            sit_orientable_set_orientation (SIT_ORIENTABLE (layout), orientation);
            sit_orientable_set_orientation (SIT_ORIENTABLE (priv->range), orientation);
            priv->orientation = orientation;
            sit_widget_update_orientation (SIT_WIDGET (self), priv->orientation);
            sit_widget_queue_resize (SIT_WIDGET (self));
            g_object_notify_by_pspec (object, pspec);
            sit_accessible_update_property (SIT_ACCESSIBLE (self),
                                            SIT_ACCESSIBLE_PROPERTY_ORIENTATION, orientation,
                                            -1);
          }
      }
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void sit_scrollbar_adjustment_changed       (SitAdjustment *adjustment,
                                                    gpointer       data);
static void sit_scrollbar_adjustment_value_changed (SitAdjustment *adjustment,
                                                    gpointer       data);

static void
sit_scrollbar_dispose (GObject *object)
{
  SitScrollbar *self = SIT_SCROLLBAR (object);
  SitScrollbarPrivate *priv = sit_scrollbar_get_instance_private (self);
  SitAdjustment *adj;

  adj = sit_range_get_adjustment (SIT_RANGE (priv->range));
  if (adj)
    {
      g_signal_handlers_disconnect_by_func (adj, sit_scrollbar_adjustment_changed, self);
      g_signal_handlers_disconnect_by_func (adj, sit_scrollbar_adjustment_value_changed, self);
    }

  g_clear_pointer (&priv->range, sit_widget_unparent);

  G_OBJECT_CLASS (sit_scrollbar_parent_class)->dispose (object);
}

static void
sit_scrollbar_class_init (SitScrollbarClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (class);

  object_class->get_property = sit_scrollbar_get_property;
  object_class->set_property = sit_scrollbar_set_property;
  object_class->dispose = sit_scrollbar_dispose;

  /**
   * SitScrollbar:adjustment:
   *
   * The `SitAdjustment` controlled by this scrollbar.
   */
  props[PROP_ADJUSTMENT] =
      g_param_spec_object ("adjustment", NULL, NULL,
                           SIT_TYPE_ADJUSTMENT,
                           SIT_PARAM_READWRITE|G_PARAM_CONSTRUCT|G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (object_class, LAST_PROP, props);

  g_object_class_override_property (object_class, PROP_ORIENTATION, "orientation");

  sit_widget_class_set_css_name (widget_class, I_("scrollbar"));
  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_BOX_LAYOUT);
  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_SCROLLBAR);
}

static void
sit_scrollbar_init (SitScrollbar *self)
{
  SitScrollbarPrivate *priv = sit_scrollbar_get_instance_private (self);

  priv->orientation = SIT_ORIENTATION_HORIZONTAL;

  priv->range = g_object_new (SIT_TYPE_RANGE, NULL);
  sit_range_set_flippable (SIT_RANGE (priv->range), TRUE);
  sit_widget_set_hexpand (priv->range, TRUE);
  sit_widget_set_vexpand (priv->range, TRUE);
  sit_widget_set_parent (priv->range, SIT_WIDGET (self));
  sit_widget_update_orientation (SIT_WIDGET (self), priv->orientation);
  sit_accessible_update_property (SIT_ACCESSIBLE (self),
                                  SIT_ACCESSIBLE_PROPERTY_ORIENTATION, priv->orientation,
                                  -1);
}

/**
 * sit_scrollbar_new:
 * @orientation: the scrollbar’s orientation.
 * @adjustment: (nullable): the [class@Sit.Adjustment] to use, or %NULL
 *   to create a new adjustment.
 *
 * Creates a new scrollbar with the given orientation.
 *
 * Returns:  the new `SitScrollbar`.
 */
SitWidget *
sit_scrollbar_new (SitOrientation  orientation,
                   SitAdjustment  *adjustment)
{
  g_return_val_if_fail (adjustment == NULL || SIT_IS_ADJUSTMENT (adjustment),
                        NULL);

  return g_object_new (SIT_TYPE_SCROLLBAR,
                       "orientation", orientation,
                       "adjustment",  adjustment,
                       NULL);
}

static void
sit_scrollbar_adjustment_changed (SitAdjustment *adjustment,
                                  gpointer       data)
{
  SitScrollbar *self = data;

  sit_accessible_update_property (SIT_ACCESSIBLE (self),
                                  SIT_ACCESSIBLE_PROPERTY_VALUE_MAX, sit_adjustment_get_upper (adjustment) -
                                                                     sit_adjustment_get_page_size (adjustment),
                                  SIT_ACCESSIBLE_PROPERTY_VALUE_MIN, sit_adjustment_get_lower (adjustment),
                                  -1);
}

static void
sit_scrollbar_adjustment_value_changed (SitAdjustment *adjustment,
                                        gpointer       data)
{
  SitScrollbar *self = data;

  sit_accessible_update_property (SIT_ACCESSIBLE (self),
                                  SIT_ACCESSIBLE_PROPERTY_VALUE_NOW, sit_adjustment_get_value (adjustment),
                                  -1);
}

/**
 * sit_scrollbar_set_adjustment:
 * @self: a `SitScrollbar`
 * @adjustment: (nullable): the adjustment to set
 *
 * Makes the scrollbar use the given adjustment.
 */
void
sit_scrollbar_set_adjustment (SitScrollbar  *self,
                              SitAdjustment *adjustment)
{
  SitScrollbarPrivate *priv = sit_scrollbar_get_instance_private (self);
  SitAdjustment *adj;

  g_return_if_fail (SIT_IS_SCROLLBAR (self));
  g_return_if_fail (adjustment == NULL || SIT_IS_ADJUSTMENT (adjustment));

  adj = sit_range_get_adjustment (SIT_RANGE (priv->range));
  if (adj == adjustment)
    return;

  if (adj)
    {
      g_signal_handlers_disconnect_by_func (adj, sit_scrollbar_adjustment_changed, self);
      g_signal_handlers_disconnect_by_func (adj, sit_scrollbar_adjustment_value_changed, self);
    }

  sit_range_set_adjustment (SIT_RANGE (priv->range), adjustment);

  if (adjustment)
    {
      g_signal_connect (adjustment, "changed",
                        G_CALLBACK (sit_scrollbar_adjustment_changed), self);
      g_signal_connect (adjustment, "value-changed",
                        G_CALLBACK (sit_scrollbar_adjustment_value_changed), self);

      sit_accessible_update_property (SIT_ACCESSIBLE (self),
                                      SIT_ACCESSIBLE_PROPERTY_VALUE_MAX, sit_adjustment_get_upper (adjustment) -
                                                                         sit_adjustment_get_page_size (adjustment),
                                      SIT_ACCESSIBLE_PROPERTY_VALUE_MIN, sit_adjustment_get_lower (adjustment),
                                      SIT_ACCESSIBLE_PROPERTY_VALUE_NOW, sit_adjustment_get_value (adjustment),
                                      -1);
    }

  g_object_notify_by_pspec (G_OBJECT (self), props[PROP_ADJUSTMENT]);
}

/**
 * sit_scrollbar_get_adjustment:
 * @self: a `SitScrollbar`
 *
 * Returns the scrollbar's adjustment.
 *
 * Returns: (transfer none): the scrollbar's adjustment
 */
SitAdjustment *
sit_scrollbar_get_adjustment (SitScrollbar  *self)
{
  SitScrollbarPrivate *priv = sit_scrollbar_get_instance_private (self);

  g_return_val_if_fail (SIT_IS_SCROLLBAR (self), NULL);

  if (priv->range)
    return sit_range_get_adjustment (SIT_RANGE (priv->range));

  return NULL;
}
