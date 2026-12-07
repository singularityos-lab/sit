/*
 * GTK - The GIMP Toolkit
 * Copyright (C) 1998, 1999 Red Hat, Inc.
 * All rights reserved.
 *
 * This Library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public License as
 * published by the Free Software Foundation; either version 2 of the
 * License, or (at your option) any later version.
 *
 * This Library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

/* Color picker button for GNOME
 *
 * Author: Federico Mena <federico@nuclecu.unam.mx>
 *
 * Modified by the GTK+ Team and others 2003.  See the AUTHORS
 * file for a list of people on the GTK+ Team.  See the ChangeLog
 * files for a list of changes.  These files are distributed with
 * GTK+ at ftp://ftp.gtk.org/pub/gtk/.
 */

#pragma once


#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitbutton.h>

G_BEGIN_DECLS


#define SIT_TYPE_COLOR_BUTTON             (sit_color_button_get_type ())
#define SIT_COLOR_BUTTON(obj)             (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_COLOR_BUTTON, SitColorButton))
#define SIT_IS_COLOR_BUTTON(obj)          (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_COLOR_BUTTON))

typedef struct _SitColorButton SitColorButton;

GDK_AVAILABLE_IN_ALL
GType        sit_color_button_get_type      (void) G_GNUC_CONST;
GDK_DEPRECATED_IN_4_10
SitWidget *  sit_color_button_new           (void);
GDK_DEPRECATED_IN_4_10
SitWidget *  sit_color_button_new_with_rgba (const GdkRGBA  *rgba);
GDK_DEPRECATED_IN_4_10
void         sit_color_button_set_title     (SitColorButton *button,
                                             const char     *title);
GDK_DEPRECATED_IN_4_10
const char *sit_color_button_get_title     (SitColorButton *button);

GDK_DEPRECATED_IN_4_10
gboolean     sit_color_button_get_modal        (SitColorButton *button);
GDK_DEPRECATED_IN_4_10
void         sit_color_button_set_modal        (SitColorButton *button,
                                                gboolean        modal);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitColorButton, g_object_unref)

G_END_DECLS

