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
 * GTK+ at ftp://ftp.gtk.org/pub/gtk/.
 */

/**
 * SitFixed:
 *
 * Places its child widgets at fixed positions and with fixed sizes.
 *
 * `SitFixed` performs no automatic layout management.
 *
 * For most applications, you should not use this container! It keeps
 * you from having to learn about the other GTK containers, but it
 * results in broken applications.  With `SitFixed`, the following
 * things will result in truncated text, overlapping widgets, and
 * other display bugs:
 *
 * - Themes, which may change widget sizes.
 *
 * - Fonts other than the one you used to write the app will of course
 *   change the size of widgets containing text; keep in mind that
 *   users may use a larger font because of difficulty reading the
 *   default, or they may be using a different OS that provides different fonts.
 *
 * - Translation of text into other languages changes its size. Also,
 *   display of non-English text will use a different font in many
 *   cases.
 *
 * In addition, `SitFixed` does not pay attention to text direction and
 * thus may produce unwanted results if your app is run under right-to-left
 * languages such as Hebrew or Arabic. That is: normally GTK will order
 * containers appropriately for the text direction, e.g. to put labels to
 * the right of the thing they label when using an RTL language, but it can’t
 * do that with `SitFixed`. So if you need to reorder widgets depending on
 * the text direction, you would need to manually detect it and adjust child
 * positions accordingly.
 *
 * Finally, fixed positioning makes it kind of annoying to add/remove
 * UI elements, since you have to reposition all the other elements. This
 * is a long-term maintenance problem for your application.
 *
 * If you know none of these things are an issue for your application,
 * and prefer the simplicity of `SitFixed`, by all means use the
 * widget. But you should be aware of the tradeoffs.
 */

#include "config.h"

#include "sitfixed.h"

#include "sitfixedlayout.h"
#include "sitprivate.h"
#include "sitwidgetprivate.h"
#include "sitbuildable.h"

typedef struct {
  SitLayoutManager *layout;
} SitFixedPrivate;

static void sit_fixed_buildable_iface_init (SitBuildableIface *iface);

G_DEFINE_TYPE_WITH_CODE (SitFixed, sit_fixed, SIT_TYPE_WIDGET,
                         G_ADD_PRIVATE (SitFixed)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_BUILDABLE,
                                                sit_fixed_buildable_iface_init))

static void
sit_fixed_compute_expand (SitWidget *widget,
                          gboolean  *hexpand_p,
                          gboolean  *vexpand_p)
{
  SitWidget *w;
  gboolean hexpand = FALSE;
  gboolean vexpand = FALSE;

  for (w = sit_widget_get_first_child (widget);
       w != NULL;
       w = sit_widget_get_next_sibling (w))
    {
      hexpand = hexpand || sit_widget_compute_expand (w, SIT_ORIENTATION_HORIZONTAL);
      vexpand = vexpand || sit_widget_compute_expand (w, SIT_ORIENTATION_VERTICAL);
    }

  *hexpand_p = hexpand;
  *vexpand_p = vexpand;
}

static SitSizeRequestMode
sit_fixed_get_request_mode (SitWidget *widget)
{
  SitWidget *w;
  int wfh = 0, hfw = 0;

  for (w = sit_widget_get_first_child (widget);
       w != NULL;
       w = sit_widget_get_next_sibling (w))
    {
      SitSizeRequestMode mode = sit_widget_get_request_mode (w);

      switch (mode)
        {
        case SIT_SIZE_REQUEST_HEIGHT_FOR_WIDTH:
          hfw ++;
          break;
        case SIT_SIZE_REQUEST_WIDTH_FOR_HEIGHT:
          wfh ++;
          break;
        case SIT_SIZE_REQUEST_CONSTANT_SIZE:
        default:
          break;
        }
    }

  if (hfw == 0 && wfh == 0)
    return SIT_SIZE_REQUEST_CONSTANT_SIZE;
  else
    return wfh > hfw ?
        SIT_SIZE_REQUEST_WIDTH_FOR_HEIGHT :
        SIT_SIZE_REQUEST_HEIGHT_FOR_WIDTH;
}

static void
sit_fixed_dispose (GObject *object)
{
  SitWidget *child;

  while ((child = sit_widget_get_first_child (SIT_WIDGET (object))))
    sit_fixed_remove (SIT_FIXED (object), child);

  G_OBJECT_CLASS (sit_fixed_parent_class)->dispose (object);
}

static void
sit_fixed_class_init (SitFixedClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  object_class->dispose = sit_fixed_dispose;

  widget_class->compute_expand = sit_fixed_compute_expand;
  widget_class->get_request_mode = sit_fixed_get_request_mode;

  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_FIXED_LAYOUT);
}

static SitBuildableIface *parent_buildable_iface;

static void
sit_fixed_buildable_add_child (SitBuildable *buildable,
                               SitBuilder   *builder,
                               GObject      *child,
                               const char   *type)
{
  if (SIT_IS_WIDGET (child))
    sit_fixed_put (SIT_FIXED (buildable), SIT_WIDGET (child), 0, 0);
  else
    parent_buildable_iface->add_child (buildable, builder, child, type);
}

static void
sit_fixed_buildable_iface_init (SitBuildableIface *iface)
{
  parent_buildable_iface = g_type_interface_peek_parent (iface);

  iface->add_child = sit_fixed_buildable_add_child;
}

static void
sit_fixed_init (SitFixed *self)
{
  SitFixedPrivate *priv = sit_fixed_get_instance_private (self);

  sit_widget_set_overflow (SIT_WIDGET (self), SIT_OVERFLOW_HIDDEN);

  priv->layout = sit_widget_get_layout_manager (SIT_WIDGET (self));
}

/**
 * sit_fixed_new:
 *
 * Creates a new `SitFixed`.
 *
 * Returns: a new `SitFixed`.
 */
SitWidget*
sit_fixed_new (void)
{
  return g_object_new (SIT_TYPE_FIXED, NULL);
}

/**
 * sit_fixed_put:
 * @fixed: a `SitFixed`
 * @widget: the widget to add
 * @x: the horizontal position to place the widget at
 * @y: the vertical position to place the widget at
 *
 * Adds a widget to a `SitFixed` at the given position.
 */
void
sit_fixed_put (SitFixed  *fixed,
               SitWidget *widget,
               double     x,
               double     y)
{
  SitFixedPrivate *priv = sit_fixed_get_instance_private (fixed);
  SitFixedLayoutChild *child_info;
  GskTransform *transform = NULL;

  g_return_if_fail (SIT_IS_FIXED (fixed));
  g_return_if_fail (SIT_IS_WIDGET (widget));
  g_return_if_fail (_sit_widget_get_parent (widget) == NULL);

  sit_widget_set_parent (widget, SIT_WIDGET (fixed));

  child_info = SIT_FIXED_LAYOUT_CHILD (sit_layout_manager_get_layout_child (priv->layout, widget));

  transform = gsk_transform_translate (transform, &GRAPHENE_POINT_INIT (x, y));
  sit_fixed_layout_child_set_transform (child_info, transform);
  gsk_transform_unref (transform);
}

/**
 * sit_fixed_get_child_position:
 * @fixed: a `SitFixed`
 * @widget: a child of @fixed
 * @x: (out): the horizontal position of the @widget
 * @y: (out): the vertical position of the @widget
 *
 * Retrieves the translation transformation of the
 * given child `SitWidget` in the `SitFixed`.
 *
 * See also: [method@Sit.Fixed.get_child_transform].
 */
void
sit_fixed_get_child_position (SitFixed  *fixed,
                              SitWidget *widget,
                              double    *x,
                              double    *y)
{
  graphene_point_t p;

  g_return_if_fail (SIT_IS_FIXED (fixed));
  g_return_if_fail (SIT_IS_WIDGET (widget));
  g_return_if_fail (x != NULL);
  g_return_if_fail (y != NULL);
  g_return_if_fail (sit_widget_get_parent (widget) == SIT_WIDGET (fixed));


  if (!sit_widget_compute_point (widget, SIT_WIDGET (fixed),
                                 &GRAPHENE_POINT_INIT (0, 0), &p))
    graphene_point_init (&p, 0, 0);

  *x = p.x;
  *y = p.y;
}

/**
 * sit_fixed_set_child_transform:
 * @fixed: a `SitFixed`
 * @widget: a `SitWidget`, child of @fixed
 * @transform: (nullable): the transformation assigned to @widget
 *   to reset @widget's transform
 *
 * Sets the transformation for @widget.
 *
 * This is a convenience function that retrieves the
 * [class@Sit.FixedLayoutChild] instance associated to
 * @widget and calls [method@Sit.FixedLayoutChild.set_transform].
 */
void
sit_fixed_set_child_transform (SitFixed     *fixed,
                               SitWidget    *widget,
                               GskTransform *transform)
{
  SitFixedPrivate *priv = sit_fixed_get_instance_private (fixed);
  SitFixedLayoutChild *child_info;

  g_return_if_fail (SIT_IS_FIXED (fixed));
  g_return_if_fail (SIT_IS_WIDGET (widget));
  g_return_if_fail (sit_widget_get_parent (widget) == SIT_WIDGET (fixed));

  child_info = SIT_FIXED_LAYOUT_CHILD (sit_layout_manager_get_layout_child (priv->layout, widget));
  sit_fixed_layout_child_set_transform (child_info, transform);
}

/**
 * sit_fixed_get_child_transform:
 * @fixed: a `SitFixed`
 * @widget: a `SitWidget`, child of @fixed
 *
 * Retrieves the transformation for @widget set using
 * sit_fixed_set_child_transform().
 *
 * Returns: (transfer none) (nullable): a `GskTransform`
 */
GskTransform *
sit_fixed_get_child_transform (SitFixed  *fixed,
                               SitWidget *widget)
{
  SitFixedPrivate *priv = sit_fixed_get_instance_private (fixed);
  SitFixedLayoutChild *child_info;

  g_return_val_if_fail (SIT_IS_FIXED (fixed), NULL);
  g_return_val_if_fail (SIT_IS_WIDGET (widget), NULL);
  g_return_val_if_fail (sit_widget_get_parent (widget) == SIT_WIDGET (fixed), NULL);

  child_info = SIT_FIXED_LAYOUT_CHILD (sit_layout_manager_get_layout_child (priv->layout, widget));
  return sit_fixed_layout_child_get_transform (child_info);
}

/**
 * sit_fixed_move:
 * @fixed: a `SitFixed`
 * @widget: the child widget
 * @x: the horizontal position to move the widget to
 * @y: the vertical position to move the widget to
 *
 * Sets a translation transformation to the given @x and @y
 * coordinates to the child @widget of the `SitFixed`.
 */
void
sit_fixed_move (SitFixed  *fixed,
                SitWidget *widget,
                double     x,
                double     y)
{
  SitFixedPrivate *priv = sit_fixed_get_instance_private (fixed);
  SitFixedLayoutChild *child_info;
  GskTransform *transform = NULL;

  g_return_if_fail (SIT_IS_FIXED (fixed));
  g_return_if_fail (SIT_IS_WIDGET (widget));
  g_return_if_fail (sit_widget_get_parent (widget) == SIT_WIDGET (fixed));

  child_info = SIT_FIXED_LAYOUT_CHILD (sit_layout_manager_get_layout_child (priv->layout,  widget));

  transform = gsk_transform_translate (transform, &GRAPHENE_POINT_INIT (x, y));
  sit_fixed_layout_child_set_transform (child_info, transform);
  gsk_transform_unref (transform);
}

/**
 * sit_fixed_remove:
 * @fixed: a `SitFixed`
 * @widget: the child widget to remove
 *
 * Removes a child from @fixed.
 */
void
sit_fixed_remove (SitFixed  *fixed,
                  SitWidget *widget)
{
  g_return_if_fail (SIT_IS_FIXED (fixed));
  g_return_if_fail (SIT_IS_WIDGET (widget));
  g_return_if_fail (sit_widget_get_parent (widget) == SIT_WIDGET (fixed));

  sit_widget_unparent (widget);
}
