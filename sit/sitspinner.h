/* GTK - The GIMP Toolkit
 *
 * Copyright (C) 2007 John Stowers, Neil Jagdish Patel.
 * Copyright (C) 2009 Bastien Nocera, David Zeuthen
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
 *
 * Code adapted from egg-spinner
 * by Christian Hergert <christian.hergert@gmail.com>
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitwidget.h>

G_BEGIN_DECLS

#define SIT_TYPE_SPINNER           (sit_spinner_get_type ())
#define SIT_SPINNER(obj)           (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_SPINNER, SitSpinner))
#define SIT_IS_SPINNER(obj)        (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_SPINNER))

typedef struct _SitSpinner      SitSpinner;


GDK_AVAILABLE_IN_ALL
GType      sit_spinner_get_type     (void) G_GNUC_CONST;
GDK_AVAILABLE_IN_ALL
SitWidget *sit_spinner_new          (void);
GDK_AVAILABLE_IN_ALL
void       sit_spinner_start        (SitSpinner *spinner);
GDK_AVAILABLE_IN_ALL
void       sit_spinner_stop         (SitSpinner *spinner);
GDK_AVAILABLE_IN_ALL
void       sit_spinner_set_spinning (SitSpinner *spinner,
                                     gboolean    spinning);
GDK_AVAILABLE_IN_ALL
gboolean   sit_spinner_get_spinning (SitSpinner *spinner);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitSpinner, g_object_unref)

G_END_DECLS

