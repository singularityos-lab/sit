/* sitcellrenderertext.h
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


#define SIT_TYPE_CELL_RENDERER_TEXT		(sit_cell_renderer_text_get_type ())
#define SIT_CELL_RENDERER_TEXT(obj)		(G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_CELL_RENDERER_TEXT, SitCellRendererText))
#define SIT_CELL_RENDERER_TEXT_CLASS(klass)	(G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_CELL_RENDERER_TEXT, SitCellRendererTextClass))
#define SIT_IS_CELL_RENDERER_TEXT(obj)		(G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_CELL_RENDERER_TEXT))
#define SIT_IS_CELL_RENDERER_TEXT_CLASS(klass)	(G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_CELL_RENDERER_TEXT))
#define SIT_CELL_RENDERER_TEXT_GET_CLASS(obj)   (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_CELL_RENDERER_TEXT, SitCellRendererTextClass))

typedef struct _SitCellRendererText              SitCellRendererText;
typedef struct _SitCellRendererTextClass         SitCellRendererTextClass;

struct _SitCellRendererText
{
  SitCellRenderer parent;
};

struct _SitCellRendererTextClass
{
  SitCellRendererClass parent_class;

  void (* edited) (SitCellRendererText *cell_renderer_text,
		   const char          *path,
		   const char          *new_text);

  /*< private >*/

  gpointer padding[8];
};

GDK_AVAILABLE_IN_ALL
GType            sit_cell_renderer_text_get_type (void) G_GNUC_CONST;
GDK_DEPRECATED_IN_4_10
SitCellRenderer *sit_cell_renderer_text_new      (void);

GDK_DEPRECATED_IN_4_10
void             sit_cell_renderer_text_set_fixed_height_from_font (SitCellRendererText *renderer,
								    int                  number_of_rows);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitCellRendererText, g_object_unref)

G_END_DECLS

