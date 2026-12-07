/*
 * sitinfobar.h
 * This file is part of GTK
 *
 * Copyright (C) 2005 - Paolo Maggi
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
 * Modified by the gedit Team, 2005. See the gedit AUTHORS file for a
 * list of people on the gedit Team.
 * See the gedit ChangeLog files for a list of changes.
 *
 * Modified by the GTK+ Team, 2008-2009.
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitwidget.h>
#include <sit/sitenums.h>

G_BEGIN_DECLS

#define SIT_TYPE_INFO_BAR              (sit_info_bar_get_type())
#define SIT_INFO_BAR(obj)              (G_TYPE_CHECK_INSTANCE_CAST((obj), SIT_TYPE_INFO_BAR, SitInfoBar))
#define SIT_IS_INFO_BAR(obj)           (G_TYPE_CHECK_INSTANCE_TYPE((obj), SIT_TYPE_INFO_BAR))

typedef struct _SitInfoBar SitInfoBar;

GDK_AVAILABLE_IN_ALL
GType          sit_info_bar_get_type               (void) G_GNUC_CONST;
GDK_DEPRECATED_IN_4_10
SitWidget     *sit_info_bar_new                    (void);

GDK_DEPRECATED_IN_4_10
SitWidget     *sit_info_bar_new_with_buttons       (const char     *first_button_text,
                                                    ...);

GDK_DEPRECATED_IN_4_10
void           sit_info_bar_add_action_widget      (SitInfoBar     *info_bar,
                                                    SitWidget      *child,
                                                    int             response_id);
GDK_DEPRECATED_IN_4_10
void           sit_info_bar_remove_action_widget   (SitInfoBar     *info_bar,
                                                    SitWidget      *widget);
GDK_DEPRECATED_IN_4_10
SitWidget     *sit_info_bar_add_button             (SitInfoBar     *info_bar,
                                                    const char     *button_text,
                                                    int             response_id);
GDK_DEPRECATED_IN_4_10
void           sit_info_bar_add_buttons            (SitInfoBar     *info_bar,
                                                    const char     *first_button_text,
                                                    ...);
GDK_DEPRECATED_IN_4_10
void           sit_info_bar_add_child              (SitInfoBar     *info_bar,
                                                    SitWidget      *widget);
GDK_DEPRECATED_IN_4_10
void           sit_info_bar_remove_child           (SitInfoBar     *info_bar,
                                                    SitWidget      *widget);

GDK_DEPRECATED_IN_4_10
void           sit_info_bar_set_response_sensitive (SitInfoBar     *info_bar,
                                                    int             response_id,
                                                    gboolean        setting);
GDK_DEPRECATED_IN_4_10
void           sit_info_bar_set_default_response   (SitInfoBar     *info_bar,
                                                    int             response_id);

GDK_DEPRECATED_IN_4_10
void           sit_info_bar_response               (SitInfoBar     *info_bar,
                                                    int             response_id);

GDK_DEPRECATED_IN_4_10
void           sit_info_bar_set_message_type       (SitInfoBar     *info_bar,
                                                    SitMessageType  message_type);
GDK_DEPRECATED_IN_4_10
SitMessageType sit_info_bar_get_message_type       (SitInfoBar     *info_bar);

GDK_DEPRECATED_IN_4_10
void           sit_info_bar_set_show_close_button  (SitInfoBar     *info_bar,
                                                    gboolean        setting);
GDK_DEPRECATED_IN_4_10
gboolean       sit_info_bar_get_show_close_button  (SitInfoBar     *info_bar);

GDK_DEPRECATED_IN_4_10
void           sit_info_bar_set_revealed           (SitInfoBar     *info_bar,
                                                    gboolean        revealed);
GDK_DEPRECATED_IN_4_10
gboolean       sit_info_bar_get_revealed           (SitInfoBar     *info_bar);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitInfoBar, g_object_unref)

G_END_DECLS

