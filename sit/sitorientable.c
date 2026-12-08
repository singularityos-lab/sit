/* GTK - The GIMP Toolkit
 * Copyright (C) 1995-1997 Peter Mattis, Spencer Kimball and Josh MacDonald
 *
 * sitorientable.c
 * Copyright (C) 2008 Imendio AB
 * Contact: Michael Natterer <mitch@imendio.com>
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

#include "sitorientable.h"

#include "sitprivate.h"
#include "sitwidgetprivate.h"
#include "sittypebuiltins.h"


/**
 * SitOrientable:
 *
 * An interface for widgets that can be oriented horizontally or vertically.
 *
 * `SitOrientable` is more flexible in that it allows the orientation to be
 * changed at runtime, allowing the widgets to “flip”.
 *
 * ## CSS nodes
 *
 * `SitWidget` types implementing the `SitOrientable` interface will
 * automatically acquire the `horizontal` or `vertical` CSS class depending on
 * the value of the [property@Sit.Orientable:orientation] property.

 */


typedef SitOrientableIface SitOrientableInterface;
G_DEFINE_INTERFACE (SitOrientable, sit_orientable, G_TYPE_OBJECT)

static void
sit_orientable_default_init (SitOrientableInterface *iface)
{
  /**
   * SitOrientable:orientation:
   *
   * The orientation of the orientable.
   **/
  g_object_interface_install_property (iface,
                                       g_param_spec_enum ("orientation", NULL, NULL,
                                                          SIT_TYPE_ORIENTATION,
                                                          SIT_ORIENTATION_HORIZONTAL,
                                                          SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY));
}

/**
 * sit_orientable_set_orientation:
 * @orientable: a `SitOrientable`
 * @orientation: the orientable’s new orientation
 *
 * Sets the orientation of the @orientable.
 */
void
sit_orientable_set_orientation (SitOrientable  *orientable,
                                SitOrientation  orientation)
{
  g_return_if_fail (SIT_IS_ORIENTABLE (orientable));

  g_object_set (orientable,
                "orientation", orientation,
                NULL);

  if (SIT_IS_WIDGET (orientable))
    sit_widget_update_orientation (SIT_WIDGET (orientable), orientation);
}

/**
 * sit_orientable_get_orientation:
 * @orientable: a `SitOrientable`
 *
 * Retrieves the orientation of the @orientable.
 *
 * Returns: the orientation of the @orientable
 */
SitOrientation
sit_orientable_get_orientation (SitOrientable *orientable)
{
  SitOrientation orientation;

  g_return_val_if_fail (SIT_IS_ORIENTABLE (orientable),
                        SIT_ORIENTATION_HORIZONTAL);

  g_object_get (orientable,
                "orientation", &orientation,
                NULL);

  return orientation;
}
