/* SIT - The GIMP Drawing Kit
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

#pragma once

#if !defined (__SIT_DISPLAY_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/display.h> can be included directly."
#endif

#include <sit/display/sitdisplaytypes.h>

G_BEGIN_DECLS

struct _SitRGBA
{
  float red;
  float green;
  float blue;
  float alpha;
};

#define SIT_TYPE_RGBA (sit_rgba_get_type ())

SIT_AVAILABLE_IN_ALL
GType     sit_rgba_get_type  (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitRGBA * sit_rgba_copy      (const SitRGBA *rgba);
SIT_AVAILABLE_IN_ALL
void      sit_rgba_free      (SitRGBA       *rgba);

SIT_AVAILABLE_IN_ALL
gboolean  sit_rgba_is_clear  (const SitRGBA *rgba) G_GNUC_PURE;
SIT_AVAILABLE_IN_ALL
gboolean  sit_rgba_is_opaque (const SitRGBA *rgba) G_GNUC_PURE;

SIT_AVAILABLE_IN_ALL
guint     sit_rgba_hash      (gconstpointer  p) G_GNUC_PURE;
SIT_AVAILABLE_IN_ALL
gboolean  sit_rgba_equal     (gconstpointer  p1,
                              gconstpointer  p2) G_GNUC_PURE;

SIT_AVAILABLE_IN_ALL
gboolean  sit_rgba_parse     (SitRGBA       *rgba,
                              const char    *spec);
SIT_AVAILABLE_IN_ALL
char *   sit_rgba_to_string (const SitRGBA *rgba) G_GNUC_MALLOC;

SIT_AVAILABLE_IN_4_22
GString *sit_rgba_print     (const SitRGBA *rgba,
                             GString       *string);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitRGBA, sit_rgba_free)

G_END_DECLS

