/*
 * Copyright (c) 2020 Alexander Mikhaylenko <alexm@gnome.org>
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
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitwidget.h>

G_BEGIN_DECLS

#define SIT_TYPE_WINDOW_CONTROLS (sit_window_controls_get_type ())

GDK_AVAILABLE_IN_ALL
G_DECLARE_FINAL_TYPE (SitWindowControls, sit_window_controls, SIT, WINDOW_CONTROLS, SitWidget)

GDK_AVAILABLE_IN_ALL
SitWidget *  sit_window_controls_new                   (SitPackType        side);

GDK_AVAILABLE_IN_ALL
SitPackType  sit_window_controls_get_side              (SitWindowControls *self);

GDK_AVAILABLE_IN_ALL
void         sit_window_controls_set_side              (SitWindowControls *self,
                                                        SitPackType        side);

GDK_AVAILABLE_IN_ALL
const char * sit_window_controls_get_decoration_layout (SitWindowControls *self);

GDK_AVAILABLE_IN_ALL
void         sit_window_controls_set_decoration_layout (SitWindowControls *self,
                                                        const char        *layout);

GDK_AVAILABLE_IN_4_18
gboolean     sit_window_controls_get_use_native_controls (SitWindowControls *self);

GDK_AVAILABLE_IN_4_18
void         sit_window_controls_set_use_native_controls (SitWindowControls *self,
                                                          gboolean           setting);

GDK_AVAILABLE_IN_ALL
gboolean     sit_window_controls_get_empty             (SitWindowControls *self);

G_END_DECLS
