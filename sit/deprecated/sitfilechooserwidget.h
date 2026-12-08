/* GTK - The GIMP Toolkit
 * sitfilechooserwidget.h: Embeddable file selector widget
 * Copyright (C) 2003, Red Hat, Inc.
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

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/deprecated/sitfilechooser.h>
#include <sit/sitbox.h>

G_BEGIN_DECLS

#define SIT_TYPE_FILE_CHOOSER_WIDGET             (sit_file_chooser_widget_get_type ())
#define SIT_FILE_CHOOSER_WIDGET(obj)             (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_FILE_CHOOSER_WIDGET, SitFileChooserWidget))
#define SIT_IS_FILE_CHOOSER_WIDGET(obj)          (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_FILE_CHOOSER_WIDGET))

typedef struct _SitFileChooserWidget        SitFileChooserWidget;

GDK_AVAILABLE_IN_ALL
GType      sit_file_chooser_widget_get_type         (void) G_GNUC_CONST;
GDK_DEPRECATED_IN_4_10
SitWidget *sit_file_chooser_widget_new              (SitFileChooserAction  action);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitFileChooserWidget, g_object_unref)

G_END_DECLS

