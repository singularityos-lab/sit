/*
 * Copyright (c) 2013 Red Hat, Inc.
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

#define SIT_TYPE_HEADER_BAR            (sit_header_bar_get_type ())
#define SIT_HEADER_BAR(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_HEADER_BAR, SitHeaderBar))
#define SIT_IS_HEADER_BAR(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_HEADER_BAR))

typedef struct _SitHeaderBar              SitHeaderBar;

SIT_AVAILABLE_IN_ALL
GType        sit_header_bar_get_type          (void) G_GNUC_CONST;
SIT_AVAILABLE_IN_ALL
SitWidget   *sit_header_bar_new               (void);

SIT_AVAILABLE_IN_ALL
void         sit_header_bar_set_title_widget  (SitHeaderBar *bar,
                                               SitWidget    *title_widget);
SIT_AVAILABLE_IN_ALL
SitWidget   *sit_header_bar_get_title_widget  (SitHeaderBar *bar);
SIT_AVAILABLE_IN_ALL
void         sit_header_bar_pack_start        (SitHeaderBar *bar,
                                               SitWidget    *child);
SIT_AVAILABLE_IN_ALL
void         sit_header_bar_pack_end          (SitHeaderBar *bar,
                                               SitWidget    *child);
SIT_AVAILABLE_IN_ALL
void         sit_header_bar_remove            (SitHeaderBar *bar,
                                               SitWidget    *child);

SIT_AVAILABLE_IN_ALL
gboolean     sit_header_bar_get_show_title_buttons (SitHeaderBar *bar);

SIT_AVAILABLE_IN_ALL
void         sit_header_bar_set_show_title_buttons (SitHeaderBar *bar,
                                                    gboolean      setting);

SIT_AVAILABLE_IN_ALL
void         sit_header_bar_set_decoration_layout (SitHeaderBar *bar,
                                                   const char   *layout);
SIT_AVAILABLE_IN_ALL
const char *sit_header_bar_get_decoration_layout (SitHeaderBar *bar);

SIT_AVAILABLE_IN_4_18
gboolean     sit_header_bar_get_use_native_controls (SitHeaderBar *bar);

SIT_AVAILABLE_IN_4_18
void         sit_header_bar_set_use_native_controls (SitHeaderBar *bar,
                                                     gboolean      setting);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitHeaderBar, g_object_unref)

G_END_DECLS

