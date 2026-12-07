/* sitscrollable.c
 * Copyright (C) 2008 Tadej Borovšak <tadeboro@gmail.com>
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

/**
 * SitScrollable:
 *
 * An interface for widgets with native scrolling ability.
 *
 * To implement this interface you should override the
 * [property@Sit.Scrollable:hadjustment] and
 * [property@Sit.Scrollable:vadjustment] properties.
 *
 * ## Creating a scrollable widget
 *
 * All scrollable widgets should do the following.
 *
 * - When a parent widget sets the scrollable child widget’s adjustments,
 *   the widget should connect to the [signal@Sit.Adjustment::value-changed]
 *   signal. The child widget should then populate the adjustments’ properties
 *   as soon as possible, which usually means queueing an allocation right away
 *   and populating the properties in the [vfunc@Sit.Widget.size_allocate]
 *   implementation.
 *
 * - Because its preferred size is the size for a fully expanded widget,
 *   the scrollable widget must be able to cope with underallocations.
 *   This means that it must accept any value passed to its
 *   [vfunc@Sit.Widget.size_allocate] implementation.
 *
 * - When the parent allocates space to the scrollable child widget,
 *   the widget must ensure the adjustments’ property values are correct and up
 *   to date, for example using [method@Sit.Adjustment.configure].
 *
 * - When any of the adjustments emits the [signal@Sit.Adjustment::value-changed]
 *   signal, the scrollable widget should scroll its contents.
 */

#include "config.h"

#include "sitscrollable.h"

#include "sitadjustment.h"
#include "sitprivate.h"
#include "sittypebuiltins.h"

G_DEFINE_INTERFACE (SitScrollable, sit_scrollable, G_TYPE_OBJECT)

static void
sit_scrollable_default_init (SitScrollableInterface *iface)
{
  GParamSpec *pspec;

  /**
   * SitScrollable:hadjustment:
   *
   * Horizontal `SitAdjustment` of the scrollable widget.
   *
   * This adjustment is shared between the scrollable widget and its parent.
   */
  pspec = g_param_spec_object ("hadjustment", NULL, NULL,
                               SIT_TYPE_ADJUSTMENT,
                               SIT_PARAM_READWRITE | G_PARAM_CONSTRUCT);
  g_object_interface_install_property (iface, pspec);

  /**
   * SitScrollable:vadjustment:
   *
   * Vertical `SitAdjustment` of the scrollable widget.
   *
   * This adjustment is shared between the scrollable widget and its parent.
   */
  pspec = g_param_spec_object ("vadjustment", NULL, NULL,
                               SIT_TYPE_ADJUSTMENT,
                               SIT_PARAM_READWRITE | G_PARAM_CONSTRUCT);
  g_object_interface_install_property (iface, pspec);

  /**
   * SitScrollable:hscroll-policy:
   *
   * Determines when horizontal scrolling should start.
   */
  pspec = g_param_spec_enum ("hscroll-policy", NULL, NULL,
			     SIT_TYPE_SCROLLABLE_POLICY,
			     SIT_SCROLL_MINIMUM,
			     SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);
  g_object_interface_install_property (iface, pspec);

  /**
   * SitScrollable:vscroll-policy:
   *
   * Determines when vertical scrolling should start.
   */
  pspec = g_param_spec_enum ("vscroll-policy", NULL, NULL,
			     SIT_TYPE_SCROLLABLE_POLICY,
			     SIT_SCROLL_MINIMUM,
			     SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);
  g_object_interface_install_property (iface, pspec);
}

/**
 * sit_scrollable_get_hadjustment:
 * @scrollable: a `SitScrollable`
 *
 * Retrieves the `SitAdjustment` used for horizontal scrolling.
 *
 * Returns: (transfer none) (nullable): horizontal `SitAdjustment`.
 */
SitAdjustment *
sit_scrollable_get_hadjustment (SitScrollable *scrollable)
{
  SitAdjustment *adj = NULL;

  g_return_val_if_fail (SIT_IS_SCROLLABLE (scrollable), NULL);

  g_object_get (scrollable, "hadjustment", &adj, NULL);

  /* Horrid hack; g_object_get() returns a new reference but
   * that contradicts the memory management conventions
   * for accessors.
   */
  if (adj)
    g_object_unref (adj);

  return adj;
}

/**
 * sit_scrollable_set_hadjustment:
 * @scrollable: a `SitScrollable`
 * @hadjustment: (nullable): a `SitAdjustment`
 *
 * Sets the horizontal adjustment of the `SitScrollable`.
 */
void
sit_scrollable_set_hadjustment (SitScrollable *scrollable,
                                SitAdjustment *hadjustment)
{
  g_return_if_fail (SIT_IS_SCROLLABLE (scrollable));
  g_return_if_fail (hadjustment == NULL || SIT_IS_ADJUSTMENT (hadjustment));

  g_object_set (scrollable, "hadjustment", hadjustment, NULL);
}

/**
 * sit_scrollable_get_vadjustment:
 * @scrollable: a `SitScrollable`
 *
 * Retrieves the `SitAdjustment` used for vertical scrolling.
 *
 * Returns: (transfer none) (nullable): vertical `SitAdjustment`.
 */
SitAdjustment *
sit_scrollable_get_vadjustment (SitScrollable *scrollable)
{
  SitAdjustment *adj = NULL;

  g_return_val_if_fail (SIT_IS_SCROLLABLE (scrollable), NULL);

  g_object_get (scrollable, "vadjustment", &adj, NULL);

  /* Horrid hack; g_object_get() returns a new reference but
   * that contradicts the memory management conventions
   * for accessors.
   */
  if (adj)
    g_object_unref (adj);

  return adj;
}

/**
 * sit_scrollable_set_vadjustment:
 * @scrollable: a `SitScrollable`
 * @vadjustment: (nullable): a `SitAdjustment`
 *
 * Sets the vertical adjustment of the `SitScrollable`.
 */
void
sit_scrollable_set_vadjustment (SitScrollable *scrollable,
                                SitAdjustment *vadjustment)
{
  g_return_if_fail (SIT_IS_SCROLLABLE (scrollable));
  g_return_if_fail (vadjustment == NULL || SIT_IS_ADJUSTMENT (vadjustment));

  g_object_set (scrollable, "vadjustment", vadjustment, NULL);
}


/**
 * sit_scrollable_get_hscroll_policy:
 * @scrollable: a `SitScrollable`
 *
 * Gets the horizontal `SitScrollablePolicy`.
 *
 * Returns: The horizontal `SitScrollablePolicy`.
 */
SitScrollablePolicy
sit_scrollable_get_hscroll_policy (SitScrollable *scrollable)
{
  SitScrollablePolicy policy;

  g_return_val_if_fail (SIT_IS_SCROLLABLE (scrollable), SIT_SCROLL_MINIMUM);

  g_object_get (scrollable, "hscroll-policy", &policy, NULL);

  return policy;
}

/**
 * sit_scrollable_set_hscroll_policy:
 * @scrollable: a `SitScrollable`
 * @policy: the horizontal `SitScrollablePolicy`
 *
 * Sets the `SitScrollablePolicy`.
 *
 * The policy determines whether horizontal scrolling should start
 * below the minimum width or below the natural width.
 */
void
sit_scrollable_set_hscroll_policy (SitScrollable       *scrollable,
				   SitScrollablePolicy  policy)
{
  g_return_if_fail (SIT_IS_SCROLLABLE (scrollable));

  g_object_set (scrollable, "hscroll-policy", policy, NULL);
}

/**
 * sit_scrollable_get_vscroll_policy:
 * @scrollable: a `SitScrollable`
 *
 * Gets the vertical `SitScrollablePolicy`.
 *
 * Returns: The vertical `SitScrollablePolicy`.
 */
SitScrollablePolicy
sit_scrollable_get_vscroll_policy (SitScrollable *scrollable)
{
  SitScrollablePolicy policy;

  g_return_val_if_fail (SIT_IS_SCROLLABLE (scrollable), SIT_SCROLL_MINIMUM);

  g_object_get (scrollable, "vscroll-policy", &policy, NULL);

  return policy;
}

/**
 * sit_scrollable_set_vscroll_policy:
 * @scrollable: a `SitScrollable`
 * @policy: the vertical `SitScrollablePolicy`
 *
 * Sets the `SitScrollablePolicy`.
 *
 * The policy determines whether vertical scrolling should start
 * below the minimum height or below the natural height.
 */
void
sit_scrollable_set_vscroll_policy (SitScrollable       *scrollable,
				   SitScrollablePolicy  policy)
{
  g_return_if_fail (SIT_IS_SCROLLABLE (scrollable));

  g_object_set (scrollable, "vscroll-policy", policy, NULL);
}

/**
 * sit_scrollable_get_border:
 * @scrollable: a `SitScrollable`
 * @border: (out caller-allocates): return location for the results
 *
 * Returns the size of a non-scrolling border around the
 * outside of the scrollable.
 *
 * An example for this would be treeview headers. GTK can use
 * this information to display overlaid graphics, like the
 * overshoot indication, at the right position.
 *
 * Returns: %TRUE if @border has been set
 */
gboolean
sit_scrollable_get_border (SitScrollable *scrollable,
                           SitBorder     *border)
{
  g_return_val_if_fail (SIT_IS_SCROLLABLE (scrollable), FALSE);
  g_return_val_if_fail (border != NULL, FALSE);

  if (SIT_SCROLLABLE_GET_IFACE (scrollable)->get_border)
    return SIT_SCROLLABLE_GET_IFACE (scrollable)->get_border (scrollable, border);

  return FALSE;
}
