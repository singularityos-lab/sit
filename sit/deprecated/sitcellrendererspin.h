/* SitCellRendererSpin
 * Copyright (C) 2004 Lorenzo Gil Sanchez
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

#include <sit/deprecated/sitcellrenderertext.h>

G_BEGIN_DECLS

#define SIT_TYPE_CELL_RENDERER_SPIN		(sit_cell_renderer_spin_get_type ())
#define SIT_CELL_RENDERER_SPIN(obj)		(G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_CELL_RENDERER_SPIN, SitCellRendererSpin))
#define SIT_IS_CELL_RENDERER_SPIN(obj)		(G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_CELL_RENDERER_SPIN))

typedef struct _SitCellRendererSpin        SitCellRendererSpin;

GDK_AVAILABLE_IN_ALL
GType            sit_cell_renderer_spin_get_type (void);
GDK_DEPRECATED_IN_4_10
SitCellRenderer *sit_cell_renderer_spin_new      (void);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitCellRendererSpin, g_object_unref)

G_END_DECLS

