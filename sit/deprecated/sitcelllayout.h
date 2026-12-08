/* sitcelllayout.h
 * Copyright (C) 2003  Kristian Rietveld  <kris@gtk.org>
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
#include <sit/deprecated/sitcellarea.h>
#include <sit/sitbuildable.h>
#include <sit/sitbuilder.h>

G_BEGIN_DECLS

#define SIT_TYPE_CELL_LAYOUT            (sit_cell_layout_get_type ())
#define SIT_CELL_LAYOUT(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_CELL_LAYOUT, SitCellLayout))
#define SIT_IS_CELL_LAYOUT(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_CELL_LAYOUT))
#define SIT_CELL_LAYOUT_GET_IFACE(obj)  (G_TYPE_INSTANCE_GET_INTERFACE ((obj), SIT_TYPE_CELL_LAYOUT, SitCellLayoutIface))

typedef struct _SitCellLayout           SitCellLayout; /* dummy typedef */
typedef struct _SitCellLayoutIface      SitCellLayoutIface;

/* keep in sync with SitTreeCellDataFunc */
/**
 * SitCellLayoutDataFunc:
 * @cell_layout: a `SitCellLayout`
 * @cell: the cell renderer whose value is to be set
 * @tree_model: the model
 * @iter: a `SitTreeIter` indicating the row to set the value for
 * @data: (closure): user data passed to sit_cell_layout_set_cell_data_func()
 *
 * A function which should set the value of @cell_layout’s cell renderer(s)
 * as appropriate.
 *
 * Deprecated: 4.20: There is no replacement
 */
typedef void (* SitCellLayoutDataFunc) (SitCellLayout   *cell_layout,
                                        SitCellRenderer *cell,
                                        SitTreeModel    *tree_model,
                                        SitTreeIter     *iter,
                                        gpointer         data);

/**
 * SitCellLayoutIface:
 * @pack_start: Packs the cell into the beginning of cell_layout.
 * @pack_end: Adds the cell to the end of cell_layout.
 * @clear: Unsets all the mappings on all renderers on cell_layout and
 *    removes all renderers from cell_layout.
 * @add_attribute: Adds an attribute mapping to the list in
 *    cell_layout.
 * @set_cell_data_func: Sets the `SitCellLayout`DataFunc to use for
 *    cell_layout.
 * @clear_attributes: Clears all existing attributes previously set
 *    with sit_cell_layout_set_attributes().
 * @reorder: Re-inserts cell at position.
 * @get_cells: Get the cell renderers which have been added to
 *    cell_layout.
 * @get_area: Get the underlying `SitCellArea` which might be
 *    cell_layout if called on a `SitCellArea` or might be NULL if no
 *    `SitCellArea` is used by cell_layout.
 */
struct _SitCellLayoutIface
{
  /*< private >*/
  GTypeInterface g_iface;

  /*< public >*/

  /* Virtual Table */
  void (* pack_start)         (SitCellLayout         *cell_layout,
                               SitCellRenderer       *cell,
                               gboolean               expand);
  void (* pack_end)           (SitCellLayout         *cell_layout,
                               SitCellRenderer       *cell,
                               gboolean               expand);
  void (* clear)              (SitCellLayout         *cell_layout);
  void (* add_attribute)      (SitCellLayout         *cell_layout,
                               SitCellRenderer       *cell,
                               const char            *attribute,
                               int                    column);
  void (* set_cell_data_func) (SitCellLayout         *cell_layout,
                               SitCellRenderer       *cell,
                               SitCellLayoutDataFunc  func,
                               gpointer               func_data,
                               GDestroyNotify         destroy);
  void (* clear_attributes)   (SitCellLayout         *cell_layout,
                               SitCellRenderer       *cell);
  void (* reorder)            (SitCellLayout         *cell_layout,
                               SitCellRenderer       *cell,
                               int                    position);
  GList* (* get_cells)        (SitCellLayout         *cell_layout);

  SitCellArea *(* get_area)   (SitCellLayout         *cell_layout);
};

GDK_AVAILABLE_IN_ALL
GType sit_cell_layout_get_type           (void) G_GNUC_CONST;
GDK_DEPRECATED_IN_4_10
void  sit_cell_layout_pack_start         (SitCellLayout         *cell_layout,
                                          SitCellRenderer       *cell,
                                          gboolean               expand);
GDK_DEPRECATED_IN_4_10
void  sit_cell_layout_pack_end           (SitCellLayout         *cell_layout,
                                          SitCellRenderer       *cell,
                                          gboolean               expand);
GDK_DEPRECATED_IN_4_10
GList *sit_cell_layout_get_cells         (SitCellLayout         *cell_layout);
GDK_DEPRECATED_IN_4_10
void  sit_cell_layout_clear              (SitCellLayout         *cell_layout);
GDK_DEPRECATED_IN_4_10
void  sit_cell_layout_set_attributes     (SitCellLayout         *cell_layout,
                                          SitCellRenderer       *cell,
                                          ...) G_GNUC_NULL_TERMINATED;
GDK_DEPRECATED_IN_4_10
void  sit_cell_layout_add_attribute      (SitCellLayout         *cell_layout,
                                          SitCellRenderer       *cell,
                                          const char            *attribute,
                                          int                    column);
GDK_DEPRECATED_IN_4_10
void  sit_cell_layout_set_cell_data_func (SitCellLayout         *cell_layout,
                                          SitCellRenderer       *cell,
                                          SitCellLayoutDataFunc  func,
                                          gpointer               func_data,
                                          GDestroyNotify         destroy);
GDK_DEPRECATED_IN_4_10
void  sit_cell_layout_clear_attributes   (SitCellLayout         *cell_layout,
                                          SitCellRenderer       *cell);
GDK_DEPRECATED_IN_4_10
void  sit_cell_layout_reorder            (SitCellLayout         *cell_layout,
                                          SitCellRenderer       *cell,
                                          int                    position);
GDK_DEPRECATED_IN_4_10
SitCellArea *sit_cell_layout_get_area    (SitCellLayout         *cell_layout);

gboolean _sit_cell_layout_buildable_custom_tag_start (SitBuildable       *buildable,
                                                      SitBuilder         *builder,
                                                      GObject            *child,
                                                      const char         *tagname,
                                                      SitBuildableParser *parser,
                                                      gpointer           *data);
gboolean _sit_cell_layout_buildable_custom_tag_end   (SitBuildable       *buildable,
                                                      SitBuilder         *builder,
                                                      GObject            *child,
                                                      const char         *tagname,
                                                      gpointer           *data);
void     _sit_cell_layout_buildable_add_child        (SitBuildable       *buildable,
                                                      SitBuilder         *builder,
                                                      GObject            *child,
                                                      const char         *type);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitCellLayout, g_object_unref)

G_END_DECLS

