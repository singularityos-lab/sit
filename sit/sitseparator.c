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

#include "config.h"

#include "sitseparator.h"

#include "sitaccessible.h"
#include "sitorientable.h"
#include "sitprivate.h"
#include "sitwidgetprivate.h"

/**
 * SitSeparator:
 *
 * Draws a horizontal or vertical line to separate other widgets.
 *
 * <picture>
 *   <source srcset="separator-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="An example SitSeparator" src="separator.png">
 * </picture>
 *
 * A `SitSeparator` can be used to group the widgets within a window.
 * It displays a line with a shadow to make it appear sunken into the
 * interface.
 *
 * # CSS nodes
 *
 * `SitSeparator` has a single CSS node with name separator. The node
 * gets one of the .horizontal or .vertical style classes.
 *
 * # Accessibility
 *
 * `SitSeparator` uses the [enum@Sit.AccessibleRole.separator] role.
 */

typedef struct _SitSeparatorClass SitSeparatorClass;

struct _SitSeparator
{
  SitWidget parent_instance;

  SitOrientation orientation;
};

struct _SitSeparatorClass
{
  SitWidgetClass parent_class;
};

enum {
  PROP_0,
  PROP_ORIENTATION
};


G_DEFINE_TYPE_WITH_CODE (SitSeparator, sit_separator, SIT_TYPE_WIDGET,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_ORIENTABLE, NULL))

static void
sit_separator_set_orientation (SitSeparator   *self,
                               SitOrientation  orientation)
{
  if (self->orientation != orientation)
    {
      self->orientation = orientation;

      sit_widget_update_orientation (SIT_WIDGET (self), orientation);
      sit_widget_queue_resize (SIT_WIDGET (self));

      sit_accessible_update_property (SIT_ACCESSIBLE (self),
                                      SIT_ACCESSIBLE_PROPERTY_ORIENTATION, orientation,
                                      -1);

      g_object_notify (G_OBJECT (self), "orientation");
    }
}

static void
sit_separator_set_property (GObject      *object,
                            guint         prop_id,
                            const GValue *value,
                            GParamSpec   *pspec)
{
  SitSeparator *separator = SIT_SEPARATOR (object);

  switch (prop_id)
    {
    case PROP_ORIENTATION:
      sit_separator_set_orientation (separator, g_value_get_enum (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_separator_get_property (GObject    *object,
                            guint       prop_id,
                            GValue     *value,
                            GParamSpec *pspec)
{
  SitSeparator *separator = SIT_SEPARATOR (object);

  switch (prop_id)
    {
    case PROP_ORIENTATION:
      g_value_set_enum (value, separator->orientation);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_separator_init (SitSeparator *separator)
{
  separator->orientation = SIT_ORIENTATION_HORIZONTAL;

  sit_widget_update_orientation (SIT_WIDGET (separator),
                                 separator->orientation);
}

static void
sit_separator_class_init (SitSeparatorClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (class);

  object_class->set_property = sit_separator_set_property;
  object_class->get_property = sit_separator_get_property;

  g_object_class_override_property (object_class, PROP_ORIENTATION, "orientation");

  sit_widget_class_set_css_name (widget_class, I_("separator"));
  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_SEPARATOR);
}

/**
 * sit_separator_new:
 * @orientation: the separator’s orientation.
 *
 * Creates a new `SitSeparator` with the given orientation.
 *
 * Returns: a new `SitSeparator`.
 */
SitWidget *
sit_separator_new (SitOrientation orientation)
{
  return g_object_new (SIT_TYPE_SEPARATOR,
                       "orientation", orientation,
                       NULL);
}
