/*
 * Copyright (C) 2014 Red Hat Inc.
 *
 * Author:
 *      Benjamin Otte <otte@gnome.org>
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

#include <sit/sit.h>


G_MODULE_EXPORT void
set_default_direction_ltr (void)
{
  g_test_message ("Attention: globally setting default text direction to LTR");
  sit_widget_set_default_direction (SIT_TEXT_DIR_LTR);
}

G_MODULE_EXPORT void
set_default_direction_rtl (void)
{
  g_test_message ("Attention: globally setting default text direction to RTL");
  sit_widget_set_default_direction (SIT_TEXT_DIR_RTL);
}

G_MODULE_EXPORT void
switch_default_direction (void)
{
  switch (sit_widget_get_default_direction ())
    {
    case SIT_TEXT_DIR_LTR:
      g_test_message ("Attention: globally switching default text direction from LTR to RTL");
      sit_widget_set_default_direction (SIT_TEXT_DIR_RTL);
      break;
    case SIT_TEXT_DIR_RTL:
      g_test_message ("Attention: globally switching default text direction from RTL to LTR");
      sit_widget_set_default_direction (SIT_TEXT_DIR_LTR);
      break;
    case SIT_TEXT_DIR_NONE:
    default:
      g_assert_not_reached ();
      break;
    }
}

G_MODULE_EXPORT void
switch_direction (SitWidget *widget)
{
  switch (sit_widget_get_direction (widget))
    {
    case SIT_TEXT_DIR_LTR:
      sit_widget_set_direction (widget, SIT_TEXT_DIR_RTL);
      break;
    case SIT_TEXT_DIR_RTL:
      sit_widget_set_direction (widget, SIT_TEXT_DIR_LTR);
      break;
    case SIT_TEXT_DIR_NONE:
    default:
      g_assert_not_reached ();
      break;
    }
}

G_MODULE_EXPORT void
swap_child (SitWidget *window)
{
  SitWidget *image;

  image = sit_image_new_from_icon_name ("go-next");
  sit_window_set_child (SIT_WINDOW (window), image);
}
