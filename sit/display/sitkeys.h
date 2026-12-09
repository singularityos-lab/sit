/* SIT - The GIMP Drawing Kit
 * Copyright (C) 2000 Red Hat, Inc.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.	 See the GNU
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

SIT_AVAILABLE_IN_ALL
const char *sit_keyval_name      (guint        keyval) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
guint    sit_keyval_from_name    (const char *keyval_name);
SIT_AVAILABLE_IN_ALL
void     sit_keyval_convert_case (guint        symbol,
				  guint       *lower,
				  guint       *upper);
SIT_AVAILABLE_IN_ALL
guint    sit_keyval_to_upper     (guint        keyval) G_GNUC_CONST;
SIT_AVAILABLE_IN_ALL
guint    sit_keyval_to_lower     (guint        keyval) G_GNUC_CONST;
SIT_AVAILABLE_IN_ALL
gboolean sit_keyval_is_upper     (guint        keyval) G_GNUC_CONST;
SIT_AVAILABLE_IN_ALL
gboolean sit_keyval_is_lower     (guint        keyval) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
guint32  sit_keyval_to_unicode   (guint        keyval) G_GNUC_CONST;
SIT_AVAILABLE_IN_ALL
guint    sit_unicode_to_keyval   (guint32      wc) G_GNUC_CONST;


G_END_DECLS

