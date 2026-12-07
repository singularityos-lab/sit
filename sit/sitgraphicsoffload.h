/* GTK - The GIMP Toolkit
 *
 * Copyright (C) 2023 Red Hat, Inc.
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
 *
 * Author:
 *      Matthias Clasen <mclasen@redhat.com>
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitwidget.h>

G_BEGIN_DECLS

#define SIT_TYPE_GRAPHICS_OFFLOAD (sit_graphics_offload_get_type ())

GDK_AVAILABLE_IN_4_14
G_DECLARE_FINAL_TYPE (SitGraphicsOffload, sit_graphics_offload, SIT, GRAPHICS_OFFLOAD, SitWidget)

GDK_AVAILABLE_IN_4_14
SitWidget *       sit_graphics_offload_new          (SitWidget                 *child);

GDK_AVAILABLE_IN_4_14
void              sit_graphics_offload_set_child    (SitGraphicsOffload        *self,
                                                     SitWidget                 *child);

GDK_AVAILABLE_IN_4_14
SitWidget *       sit_graphics_offload_get_child    (SitGraphicsOffload        *self);

/**
 * SitGraphicsOffloadEnabled:
 * @SIT_GRAPHICS_OFFLOAD_ENABLED: Graphics offloading is enabled.
 * @SIT_GRAPHICS_OFFLOAD_DISABLED: Graphics offloading is disabled.
 *
 * Represents the state of graphics offloading.
 *
 * Since: 4.14
 */
typedef enum
{
  SIT_GRAPHICS_OFFLOAD_ENABLED,
  SIT_GRAPHICS_OFFLOAD_DISABLED,
} SitGraphicsOffloadEnabled;

GDK_AVAILABLE_IN_4_14
void             sit_graphics_offload_set_enabled (SitGraphicsOffload        *self,
                                                   SitGraphicsOffloadEnabled  enabled);

GDK_AVAILABLE_IN_4_14
SitGraphicsOffloadEnabled
                 sit_graphics_offload_get_enabled  (SitGraphicsOffload        *self);

GDK_AVAILABLE_IN_4_16
void             sit_graphics_offload_set_black_background (SitGraphicsOffload *self,
                                                            gboolean            value);

GDK_AVAILABLE_IN_4_16
gboolean         sit_graphics_offload_get_black_background (SitGraphicsOffload *self);

G_END_DECLS
