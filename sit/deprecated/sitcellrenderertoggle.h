/* sitcellrenderertoggle.h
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

#include <sit/deprecated/sitcellrenderer.h>


G_BEGIN_DECLS


#define SIT_TYPE_CELL_RENDERER_TOGGLE			(sit_cell_renderer_toggle_get_type ())
#define SIT_CELL_RENDERER_TOGGLE(obj)			(G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_CELL_RENDERER_TOGGLE, SitCellRendererToggle))
#define SIT_IS_CELL_RENDERER_TOGGLE(obj)		(G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_CELL_RENDERER_TOGGLE))

typedef struct _SitCellRendererToggle              SitCellRendererToggle;


GDK_AVAILABLE_IN_ALL
GType            sit_cell_renderer_toggle_get_type       (void) G_GNUC_CONST;
GDK_DEPRECATED_IN_4_10
SitCellRenderer *sit_cell_renderer_toggle_new            (void);

GDK_DEPRECATED_IN_4_10
gboolean         sit_cell_renderer_toggle_get_radio      (SitCellRendererToggle *toggle);
GDK_DEPRECATED_IN_4_10
void             sit_cell_renderer_toggle_set_radio      (SitCellRendererToggle *toggle,
                                                          gboolean               radio);

GDK_DEPRECATED_IN_4_10
gboolean        sit_cell_renderer_toggle_get_active      (SitCellRendererToggle *toggle);
GDK_DEPRECATED_IN_4_10
void            sit_cell_renderer_toggle_set_active      (SitCellRendererToggle *toggle,
                                                          gboolean               setting);

GDK_DEPRECATED_IN_4_10
gboolean        sit_cell_renderer_toggle_get_activatable (SitCellRendererToggle *toggle);
GDK_DEPRECATED_IN_4_10
void            sit_cell_renderer_toggle_set_activatable (SitCellRendererToggle *toggle,
                                                          gboolean               setting);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitCellRendererToggle, g_object_unref)

G_END_DECLS

