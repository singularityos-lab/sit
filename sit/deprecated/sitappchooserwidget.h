/*
 * sitappchooserwidget.h: an app-chooser widget
 *
 * Copyright (C) 2004 Novell, Inc.
 * Copyright (C) 2007, 2010 Red Hat, Inc.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public License as
 * published by the Free Software Foundation; either version 2 of the
 * License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Authors: Dave Camp <dave@novell.com>
 *          Alexander Larsson <alexl@redhat.com>
 *          Cosimo Cecchi <ccecchi@redhat.com>
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitwidget.h>
#include <gio/gio.h>

G_BEGIN_DECLS

#define SIT_TYPE_APP_CHOOSER_WIDGET            (sit_app_chooser_widget_get_type ())
#define SIT_APP_CHOOSER_WIDGET(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_APP_CHOOSER_WIDGET, SitAppChooserWidget))
#define SIT_IS_APP_CHOOSER_WIDGET(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_APP_CHOOSER_WIDGET))

typedef struct _SitAppChooserWidget        SitAppChooserWidget;

GDK_AVAILABLE_IN_ALL
GType         sit_app_chooser_widget_get_type             (void) G_GNUC_CONST;

GDK_DEPRECATED_IN_4_10
SitWidget *   sit_app_chooser_widget_new                  (const char          *content_type);

GDK_DEPRECATED_IN_4_10
void          sit_app_chooser_widget_set_show_default     (SitAppChooserWidget *self,
                                                           gboolean             setting);
GDK_DEPRECATED_IN_4_10
gboolean      sit_app_chooser_widget_get_show_default     (SitAppChooserWidget *self);

GDK_DEPRECATED_IN_4_10
void          sit_app_chooser_widget_set_show_recommended (SitAppChooserWidget *self,
                                                           gboolean             setting);
GDK_DEPRECATED_IN_4_10
gboolean      sit_app_chooser_widget_get_show_recommended (SitAppChooserWidget *self);

GDK_DEPRECATED_IN_4_10
void          sit_app_chooser_widget_set_show_fallback    (SitAppChooserWidget *self,
                                                           gboolean             setting);
GDK_DEPRECATED_IN_4_10
gboolean      sit_app_chooser_widget_get_show_fallback    (SitAppChooserWidget *self);

GDK_DEPRECATED_IN_4_10
void          sit_app_chooser_widget_set_show_other       (SitAppChooserWidget *self,
                                                           gboolean             setting);
GDK_DEPRECATED_IN_4_10
gboolean      sit_app_chooser_widget_get_show_other       (SitAppChooserWidget *self);

GDK_DEPRECATED_IN_4_10
void          sit_app_chooser_widget_set_show_all         (SitAppChooserWidget *self,
                                                           gboolean             setting);
GDK_DEPRECATED_IN_4_10
gboolean      sit_app_chooser_widget_get_show_all         (SitAppChooserWidget *self);

GDK_DEPRECATED_IN_4_10
void          sit_app_chooser_widget_set_default_text     (SitAppChooserWidget *self,
                                                           const char          *text);
GDK_DEPRECATED_IN_4_10
const char * sit_app_chooser_widget_get_default_text     (SitAppChooserWidget *self);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitAppChooserWidget, g_object_unref)

G_END_DECLS

