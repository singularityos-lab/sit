/* sittreednd.h
 * Copyright (C) 2001  Red Hat, Inc.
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

#include <sit/deprecated/sittreemodel.h>

G_BEGIN_DECLS

/**
 * SIT_TYPE_TREE_ROW_DATA:
 * Magic `GType` to use when dragging rows in a `SitTreeModel`.
 *
 * Data in this format will be provided by sit_tree_create_row_drag_content()
 * and can be consumed via sit_tree_get_row_drag_data().
 */
#define SIT_TYPE_TREE_ROW_DATA (sit_tree_row_data_get_type ())
GDK_DEPRECATED_IN_4_10
GType             sit_tree_row_data_get_type (void) G_GNUC_CONST;


#define SIT_TYPE_TREE_DRAG_SOURCE            (sit_tree_drag_source_get_type ())
#define SIT_TREE_DRAG_SOURCE(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_TREE_DRAG_SOURCE, SitTreeDragSource))
#define SIT_IS_TREE_DRAG_SOURCE(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_TREE_DRAG_SOURCE))
#define SIT_TREE_DRAG_SOURCE_GET_IFACE(obj)  (G_TYPE_INSTANCE_GET_INTERFACE ((obj), SIT_TYPE_TREE_DRAG_SOURCE, SitTreeDragSourceIface))

typedef struct _SitTreeDragSource      SitTreeDragSource; /* Dummy typedef */
typedef struct _SitTreeDragSourceIface SitTreeDragSourceIface;

/**
 * SitTreeDragSourceIface:
 * @row_draggable: Asks the `SitTreeDragSource` whether a particular
 *    row can be used as the source of a DND operation.
 * @drag_data_get: Asks the `SitTreeDragSource` to fill in
 *    selection_data with a representation of the row at path.
 * @drag_data_delete: Asks the `SitTreeDragSource` to delete the row at
 *    path, because it was moved somewhere else via drag-and-drop.
 */
struct _SitTreeDragSourceIface
{
  /*< private >*/
  GTypeInterface g_iface;

  /*< public >*/

  /* VTable - not signals */

  gboolean     (* row_draggable)        (SitTreeDragSource   *drag_source,
                                         SitTreePath         *path);

  GdkContentProvider * (* drag_data_get)(SitTreeDragSource   *drag_source,
                                         SitTreePath         *path);

  gboolean     (* drag_data_delete)     (SitTreeDragSource *drag_source,
                                         SitTreePath       *path);
};

GDK_DEPRECATED_IN_4_10_FOR(SitDragSource)
GType           sit_tree_drag_source_get_type   (void) G_GNUC_CONST;

/* Returns whether the given row can be dragged */
GDK_DEPRECATED_IN_4_10_FOR(SitDragSource)
gboolean sit_tree_drag_source_row_draggable    (SitTreeDragSource *drag_source,
                                                SitTreePath       *path);

/* Deletes the given row, or returns FALSE if it can't */
GDK_DEPRECATED_IN_4_10_FOR(SitDragSource)
gboolean sit_tree_drag_source_drag_data_delete (SitTreeDragSource *drag_source,
                                                SitTreePath       *path);

/* Fills in selection_data with type selection_data->target based on
 * the row denoted by path, returns TRUE if it does anything
 */
GDK_DEPRECATED_IN_4_10_FOR(SitDragSource)
GdkContentProvider *
         sit_tree_drag_source_drag_data_get    (SitTreeDragSource *drag_source,
                                                SitTreePath       *path);

#define SIT_TYPE_TREE_DRAG_DEST            (sit_tree_drag_dest_get_type ())
#define SIT_TREE_DRAG_DEST(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_TREE_DRAG_DEST, SitTreeDragDest))
#define SIT_IS_TREE_DRAG_DEST(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_TREE_DRAG_DEST))
#define SIT_TREE_DRAG_DEST_GET_IFACE(obj)  (G_TYPE_INSTANCE_GET_INTERFACE ((obj), SIT_TYPE_TREE_DRAG_DEST, SitTreeDragDestIface))

typedef struct _SitTreeDragDest      SitTreeDragDest; /* Dummy typedef */
typedef struct _SitTreeDragDestIface SitTreeDragDestIface;

/**
 * SitTreeDragDestIface:
 * @drag_data_received: Asks the `SitTreeDragDest` to insert a row
 *    before the path dest, deriving the contents of the row from
 *    selection_data.
 * @row_drop_possible: Determines whether a drop is possible before
 *    the given dest_path, at the same depth as dest_path.
 */
struct _SitTreeDragDestIface
{
  /*< private >*/
  GTypeInterface g_iface;

  /*< public >*/

  /* VTable - not signals */

  gboolean     (* drag_data_received) (SitTreeDragDest   *drag_dest,
                                       SitTreePath       *dest,
                                       const GValue      *value);

  gboolean     (* row_drop_possible)  (SitTreeDragDest   *drag_dest,
                                       SitTreePath       *dest_path,
                                       const GValue      *value);
};

GDK_DEPRECATED_IN_4_10_FOR(SitDropTarget)
GType           sit_tree_drag_dest_get_type   (void) G_GNUC_CONST;

/* Inserts a row before dest which contains data in selection_data,
 * or returns FALSE if it can't
 */
GDK_DEPRECATED_IN_4_10_FOR(SitDropTarget)
gboolean sit_tree_drag_dest_drag_data_received (SitTreeDragDest   *drag_dest,
						SitTreePath       *dest,
						const GValue      *value);


/* Returns TRUE if we can drop before path; path may not exist. */
GDK_DEPRECATED_IN_4_10_FOR(SitDropTarget)
gboolean sit_tree_drag_dest_row_drop_possible  (SitTreeDragDest   *drag_dest,
						SitTreePath       *dest_path,
						const GValue      *value);


/* The selection data would normally have target type SIT_TREE_MODEL_ROW in this
 * case. If the target is wrong these functions return FALSE.
 */
GDK_DEPRECATED_IN_4_10_FOR(SitDragSource and SitDropTarget)
GdkContentProvider *
         sit_tree_create_row_drag_content      (SitTreeModel      *tree_model,
						SitTreePath       *path);
GDK_DEPRECATED_IN_4_10_FOR(SitDragSource and SitDropTarget)
gboolean sit_tree_get_row_drag_data            (const GValue      *value,
						SitTreeModel     **tree_model,
						SitTreePath      **path);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitTreeDragDest, g_object_unref)
G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitTreeDragSource, g_object_unref)

G_END_DECLS

