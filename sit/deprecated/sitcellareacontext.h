/* sitcellareacontext.h
 *
 * Copyright (C) 2010 Openismus GmbH
 *
 * Authors:
 *      Tristan Van Berkom <tristanvb@openismus.com>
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

#include <sit/deprecated/sitcellarea.h>

G_BEGIN_DECLS

#define SIT_TYPE_CELL_AREA_CONTEXT            (sit_cell_area_context_get_type ())
#define SIT_CELL_AREA_CONTEXT(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_CELL_AREA_CONTEXT, SitCellAreaContext))
#define SIT_CELL_AREA_CONTEXT_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_CELL_AREA_CONTEXT, SitCellAreaContextClass))
#define SIT_IS_CELL_AREA_CONTEXT(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_CELL_AREA_CONTEXT))
#define SIT_IS_CELL_AREA_CONTEXT_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_CELL_AREA_CONTEXT))
#define SIT_CELL_AREA_CONTEXT_GET_CLASS(obj)  (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_CELL_AREA_CONTEXT, SitCellAreaContextClass))

typedef struct _SitCellAreaContextPrivate       SitCellAreaContextPrivate;
typedef struct _SitCellAreaContextClass         SitCellAreaContextClass;

struct _SitCellAreaContext
{
  /*< private >*/
  GObject parent_instance;
};

/**
 * SitCellAreaContextClass:
 * @allocate: This tells the context that an allocation width or height
 *   (or both) have been decided for a group of rows. The context should
 *   store any allocations for internally aligned cells at this point so
 *   that they dont need to be recalculated at sit_cell_area_render() time.
 * @reset: Clear any previously stored information about requested and
 *   allocated sizes for the context.
 * @get_preferred_height_for_width: Returns the aligned height for the given
 *   width that context must store while collecting sizes for it’s rows.
 * @get_preferred_width_for_height: Returns the aligned width for the given
 *   height that context must store while collecting sizes for it’s rows.
 */
struct _SitCellAreaContextClass
{
  /*< private >*/
  GObjectClass parent_class;

  /*< public >*/
  void    (* allocate)                       (SitCellAreaContext *context,
                                              int                 width,
                                              int                 height);
  void    (* reset)                          (SitCellAreaContext *context);
  void    (* get_preferred_height_for_width) (SitCellAreaContext *context,
                                              int                 width,
                                              int                *minimum_height,
                                              int                *natural_height);
  void    (* get_preferred_width_for_height) (SitCellAreaContext *context,
                                              int                 height,
                                              int                *minimum_width,
                                              int                *natural_width);

  /*< private >*/

  gpointer padding[8];
};

GDK_AVAILABLE_IN_ALL
GType        sit_cell_area_context_get_type              (void) G_GNUC_CONST;

/* Main apis */
GDK_DEPRECATED_IN_4_10
SitCellArea *sit_cell_area_context_get_area                        (SitCellAreaContext *context);
GDK_DEPRECATED_IN_4_10
void         sit_cell_area_context_allocate                        (SitCellAreaContext *context,
                                                                    int                 width,
                                                                    int                 height);
GDK_DEPRECATED_IN_4_10
void         sit_cell_area_context_reset                           (SitCellAreaContext *context);

/* Apis for SitCellArea clients to consult cached values
 * for a series of SitTreeModel rows
 */
GDK_DEPRECATED_IN_4_10
void         sit_cell_area_context_get_preferred_width            (SitCellAreaContext *context,
                                                                   int                *minimum_width,
                                                                   int                *natural_width);
GDK_DEPRECATED_IN_4_10
void         sit_cell_area_context_get_preferred_height           (SitCellAreaContext *context,
                                                                   int                *minimum_height,
                                                                   int                *natural_height);
GDK_DEPRECATED_IN_4_10
void         sit_cell_area_context_get_preferred_height_for_width (SitCellAreaContext *context,
                                                                   int                 width,
                                                                   int                *minimum_height,
                                                                   int                *natural_height);
GDK_DEPRECATED_IN_4_10
void         sit_cell_area_context_get_preferred_width_for_height (SitCellAreaContext *context,
                                                                   int                 height,
                                                                   int                *minimum_width,
                                                                   int                *natural_width);
GDK_DEPRECATED_IN_4_10
void         sit_cell_area_context_get_allocation                 (SitCellAreaContext *context,
                                                                   int                *width,
                                                                   int                *height);

/* Apis for SitCellArea implementations to update cached values
 * for multiple SitTreeModel rows
 */
GDK_DEPRECATED_IN_4_10
void         sit_cell_area_context_push_preferred_width  (SitCellAreaContext *context,
                                                          int                 minimum_width,
                                                          int                 natural_width);
GDK_DEPRECATED_IN_4_10
void         sit_cell_area_context_push_preferred_height (SitCellAreaContext *context,
                                                          int                 minimum_height,
                                                          int                 natural_height);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitCellAreaContext, g_object_unref)

G_END_DECLS

