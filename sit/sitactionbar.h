/*
 * Copyright (c) 2013 - 2014 Red Hat, Inc.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY
 * or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU Lesser General Public
 * License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program; if not, write to the Free Software Foundation,
 * Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
 *
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitwidget.h>

G_BEGIN_DECLS

#define SIT_TYPE_ACTION_BAR            (sit_action_bar_get_type ())
#define SIT_ACTION_BAR(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_ACTION_BAR, SitActionBar))
#define SIT_IS_ACTION_BAR(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_ACTION_BAR))

typedef struct _SitActionBar              SitActionBar;

GDK_AVAILABLE_IN_ALL
GType        sit_action_bar_get_type          (void) G_GNUC_CONST;
GDK_AVAILABLE_IN_ALL
SitWidget   *sit_action_bar_new               (void);
GDK_AVAILABLE_IN_ALL
SitWidget   *sit_action_bar_get_center_widget (SitActionBar *action_bar);
GDK_AVAILABLE_IN_ALL
void         sit_action_bar_set_center_widget (SitActionBar *action_bar,
                                               SitWidget    *center_widget);

GDK_AVAILABLE_IN_ALL
void         sit_action_bar_pack_start        (SitActionBar *action_bar,
                                               SitWidget    *child);
GDK_AVAILABLE_IN_ALL
void         sit_action_bar_pack_end          (SitActionBar *action_bar,
                                               SitWidget    *child);

GDK_AVAILABLE_IN_ALL
void         sit_action_bar_remove            (SitActionBar *action_bar,
                                               SitWidget    *child);

GDK_AVAILABLE_IN_ALL
void        sit_action_bar_set_revealed       (SitActionBar *action_bar,
                                               gboolean      revealed);
GDK_AVAILABLE_IN_ALL
gboolean    sit_action_bar_get_revealed       (SitActionBar *action_bar);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitActionBar, g_object_unref)

G_END_DECLS

