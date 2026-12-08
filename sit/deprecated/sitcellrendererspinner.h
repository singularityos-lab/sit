/* GTK - The GIMP Toolkit
 *
 * Copyright (C) 2009 Matthias Clasen <mclasen@redhat.com>
 * Copyright (C) 2008 Richard Hughes <richard@hughsie.com>
 * Copyright (C) 2009 Bastien Nocera <hadess@hadess.net>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.         See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/deprecated/sitcellrenderer.h>

G_BEGIN_DECLS

#define SIT_TYPE_CELL_RENDERER_SPINNER            (sit_cell_renderer_spinner_get_type ())
#define SIT_CELL_RENDERER_SPINNER(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_CELL_RENDERER_SPINNER, SitCellRendererSpinner))
#define SIT_IS_CELL_RENDERER_SPINNER(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_CELL_RENDERER_SPINNER))

typedef struct _SitCellRendererSpinner        SitCellRendererSpinner;

SIT_AVAILABLE_IN_ALL
GType            sit_cell_renderer_spinner_get_type (void) G_GNUC_CONST;
SIT_DEPRECATED_IN_4_10
SitCellRenderer *sit_cell_renderer_spinner_new      (void);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitCellRendererSpinner, g_object_unref)

G_END_DECLS

