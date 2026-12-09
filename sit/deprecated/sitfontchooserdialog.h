/* GTK - The GIMP Toolkit
 * Copyright (C) 2011      Alberto Ruiz <aruiz@gnome.org>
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

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/deprecated/sitdialog.h>

G_BEGIN_DECLS

#define SIT_TYPE_FONT_CHOOSER_DIALOG              (sit_font_chooser_dialog_get_type ())
#define SIT_FONT_CHOOSER_DIALOG(obj)              (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_FONT_CHOOSER_DIALOG, SitFontChooserDialog))
#define SIT_IS_FONT_CHOOSER_DIALOG(obj)           (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_FONT_CHOOSER_DIALOG))

typedef struct _SitFontChooserDialog              SitFontChooserDialog;

SIT_AVAILABLE_IN_ALL
GType      sit_font_chooser_dialog_get_type         (void) G_GNUC_CONST;
SIT_DEPRECATED_IN_4_10
SitWidget* sit_font_chooser_dialog_new              (const char           *title,
                                                     SitWindow            *parent);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitFontChooserDialog, g_object_unref)

G_END_DECLS

