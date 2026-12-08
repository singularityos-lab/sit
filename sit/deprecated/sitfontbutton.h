/* GTK - The GIMP Toolkit
 * Copyright (C) 1998 David Abilleira Freijeiro <odaf@nexo.es>
 * All rights reserved
 * Based on gnome-color-picker by Federico Mena <federico@nuclecu.unam.mx>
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
/*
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

#define SIT_TYPE_FONT_BUTTON             (sit_font_button_get_type ())
#define SIT_FONT_BUTTON(obj)             (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_FONT_BUTTON, SitFontButton))
#define SIT_IS_FONT_BUTTON(obj)          (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_FONT_BUTTON))

typedef struct _SitFontButton        SitFontButton;

GDK_AVAILABLE_IN_ALL
GType                 sit_font_button_get_type       (void) G_GNUC_CONST;
GDK_DEPRECATED_IN_4_10
SitWidget            *sit_font_button_new            (void);
GDK_DEPRECATED_IN_4_10
SitWidget            *sit_font_button_new_with_font  (const char    *fontname);

GDK_DEPRECATED_IN_4_10
const char *         sit_font_button_get_title      (SitFontButton *font_button);
GDK_DEPRECATED_IN_4_10
void                  sit_font_button_set_title      (SitFontButton *font_button,
                                                      const char    *title);
GDK_DEPRECATED_IN_4_10
gboolean              sit_font_button_get_modal      (SitFontButton *font_button);
GDK_DEPRECATED_IN_4_10
void                  sit_font_button_set_modal      (SitFontButton *font_button,
                                                      gboolean       modal);
GDK_DEPRECATED_IN_4_10
gboolean              sit_font_button_get_use_font   (SitFontButton *font_button);
GDK_DEPRECATED_IN_4_10
void                  sit_font_button_set_use_font   (SitFontButton *font_button,
                                                      gboolean       use_font);
GDK_DEPRECATED_IN_4_10
gboolean              sit_font_button_get_use_size   (SitFontButton *font_button);
GDK_DEPRECATED_IN_4_10
void                  sit_font_button_set_use_size   (SitFontButton *font_button,
                                                      gboolean       use_size);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitFontButton, g_object_unref)

G_END_DECLS


