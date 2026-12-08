/* sitcellrendereraccel.h
 * Copyright (C) 2000  Red Hat, Inc.,  Jonathan Blandford <jrb@redhat.com>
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

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/deprecated/sitcellrenderertext.h>

G_BEGIN_DECLS

#define SIT_TYPE_CELL_RENDERER_ACCEL            (sit_cell_renderer_accel_get_type ())
#define SIT_CELL_RENDERER_ACCEL(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_CELL_RENDERER_ACCEL, SitCellRendererAccel))
#define SIT_IS_CELL_RENDERER_ACCEL(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_CELL_RENDERER_ACCEL))

typedef struct _SitCellRendererAccel SitCellRendererAccel;

/**
 * SitCellRendererAccelMode:
 * @SIT_CELL_RENDERER_ACCEL_MODE_GTK: GTK accelerators mode
 * @SIT_CELL_RENDERER_ACCEL_MODE_OTHER: Other accelerator mode
 *
 * The available modes for [property@Sit.CellRendererAccel:accel-mode].
 *
 * Deprecated: 4.20: There is no replacement
 */
typedef enum
{
  SIT_CELL_RENDERER_ACCEL_MODE_GTK,
  SIT_CELL_RENDERER_ACCEL_MODE_OTHER
} SitCellRendererAccelMode;


GDK_AVAILABLE_IN_ALL
GType            sit_cell_renderer_accel_get_type        (void) G_GNUC_CONST;
GDK_DEPRECATED_IN_4_10
SitCellRenderer *sit_cell_renderer_accel_new             (void);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitCellRendererAccel, g_object_unref)

G_END_DECLS
