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

#include "sitborder.h"

/**
 * sit_border_new:
 *
 * Allocates a new `SitBorder` struct and initializes its elements to zero.
 *
 * Returns: (transfer full): a newly allocated `SitBorder` struct.
 *  Free with [method@Sit.Border.free]
 */
SitBorder *
sit_border_new (void)
{
  return g_new0 (SitBorder, 1);
}

/**
 * sit_border_copy:
 * @border_: a `SitBorder` struct
 *
 * Copies a `SitBorder`.
 *
 * Returns: (transfer full): a copy of @border_.
 */
SitBorder *
sit_border_copy (const SitBorder *border_)
{
  SitBorder *copy;

  g_return_val_if_fail (border_ != NULL, NULL);

  copy = g_new0 (SitBorder, 1);
  memcpy (copy, border_, sizeof (SitBorder));
  return copy;
}

/**
 * sit_border_free:
 * @border_: a `SitBorder` struct
 *
 * Frees a `SitBorder`.
 */
void
sit_border_free (SitBorder *border_)
{
  g_free (border_);
}

G_DEFINE_BOXED_TYPE (SitBorder, sit_border,
                     sit_border_copy,
                     sit_border_free)
