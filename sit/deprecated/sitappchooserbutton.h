/*
 * sitappchooserbutton.h: an app-chooser button
 *
 * Copyright (C) 2010 Red Hat, Inc.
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
 * Authors: Cosimo Cecchi <ccecchi@redhat.com>
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitwidget.h>
#include <gio/gio.h>

G_BEGIN_DECLS

#define SIT_TYPE_APP_CHOOSER_BUTTON            (sit_app_chooser_button_get_type ())
#define SIT_APP_CHOOSER_BUTTON(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_APP_CHOOSER_BUTTON, SitAppChooserButton))
#define SIT_IS_APP_CHOOSER_BUTTON(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_APP_CHOOSER_BUTTON))

typedef struct _SitAppChooserButton        SitAppChooserButton;

SIT_AVAILABLE_IN_ALL
GType       sit_app_chooser_button_get_type           (void) G_GNUC_CONST;

SIT_DEPRECATED_IN_4_10
SitWidget * sit_app_chooser_button_new                (const char          *content_type);

SIT_DEPRECATED_IN_4_10
void        sit_app_chooser_button_append_separator   (SitAppChooserButton *self);
SIT_DEPRECATED_IN_4_10
void        sit_app_chooser_button_append_custom_item (SitAppChooserButton *self,
                                                       const char          *name,
                                                       const char          *label,
                                                       GIcon               *icon);
SIT_DEPRECATED_IN_4_10
void     sit_app_chooser_button_set_active_custom_item (SitAppChooserButton *self,
                                                        const char          *name);

SIT_DEPRECATED_IN_4_10
void     sit_app_chooser_button_set_show_dialog_item  (SitAppChooserButton *self,
                                                       gboolean             setting);
SIT_DEPRECATED_IN_4_10
gboolean sit_app_chooser_button_get_show_dialog_item  (SitAppChooserButton *self);
SIT_DEPRECATED_IN_4_10
void     sit_app_chooser_button_set_heading           (SitAppChooserButton *self,
                                                       const char          *heading);
SIT_DEPRECATED_IN_4_10
const char *
         sit_app_chooser_button_get_heading           (SitAppChooserButton *self);
SIT_DEPRECATED_IN_4_10
void     sit_app_chooser_button_set_show_default_item (SitAppChooserButton *self,
                                                       gboolean             setting);
SIT_DEPRECATED_IN_4_10
gboolean sit_app_chooser_button_get_show_default_item (SitAppChooserButton *self);

SIT_DEPRECATED_IN_4_10
gboolean sit_app_chooser_button_get_modal             (SitAppChooserButton *self);
SIT_DEPRECATED_IN_4_10
void     sit_app_chooser_button_set_modal             (SitAppChooserButton *self,
                                                       gboolean             modal);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitAppChooserButton, g_object_unref)

G_END_DECLS

