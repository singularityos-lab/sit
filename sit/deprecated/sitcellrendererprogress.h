/* sitcellrendererprogress.h
 * Copyright (C) 2002 Naba Kumar <kh_naba@users.sourceforge.net>
 * modified by Jörgen Scheibengruber <mfcn@gmx.de>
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

/*
 * Modified by the GTK+ Team and others 1997-2004.  See the AUTHORS
 * file for a list of people on the GTK+ Team.  See the ChangeLog
 * files for a list of changes.  These files are distributed with
 * GTK+ at ftp://ftp.gtk.org/pub/gtk/.
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/deprecated/sitcellrenderer.h>

G_BEGIN_DECLS

#define SIT_TYPE_CELL_RENDERER_PROGRESS (sit_cell_renderer_progress_get_type ())
#define SIT_CELL_RENDERER_PROGRESS(obj) (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_CELL_RENDERER_PROGRESS, SitCellRendererProgress))
#define SIT_IS_CELL_RENDERER_PROGRESS(obj)	  (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_CELL_RENDERER_PROGRESS))

typedef struct _SitCellRendererProgress         SitCellRendererProgress;

GDK_AVAILABLE_IN_ALL
GType		 sit_cell_renderer_progress_get_type (void) G_GNUC_CONST;
GDK_DEPRECATED_IN_4_10
SitCellRenderer* sit_cell_renderer_progress_new      (void);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitCellRendererProgress, g_object_unref)

G_END_DECLS

