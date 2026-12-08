/* sitcellareaboxcontext.h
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

#include <sit/deprecated/sitcellareacontext.h>
#include <sit/deprecated/sitcellareabox.h>
#include <sit/deprecated/sitcellrenderer.h>
#include <sit/sitsizerequest.h>

G_BEGIN_DECLS

#define SIT_TYPE_CELL_AREA_BOX_CONTEXT            (_sit_cell_area_box_context_get_type ())
#define SIT_CELL_AREA_BOX_CONTEXT(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_CELL_AREA_BOX_CONTEXT, SitCellAreaBoxContext))
#define SIT_CELL_AREA_BOX_CONTEXT_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_CELL_AREA_BOX_CONTEXT, SitCellAreaBoxContextClass))
#define SIT_IS_CELL_AREA_BOX_CONTEXT(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_CELL_AREA_BOX_CONTEXT))
#define SIT_IS_CELL_AREA_BOX_CONTEXT_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_CELL_AREA_BOX_CONTEXT))
#define SIT_CELL_AREA_BOX_CONTEXT_GET_CLASS(obj)  (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_CELL_AREA_BOX_CONTEXT, SitCellAreaBoxContextClass))

typedef struct _SitCellAreaBoxContext              SitCellAreaBoxContext;
typedef struct _SitCellAreaBoxContextClass         SitCellAreaBoxContextClass;
typedef struct _SitCellAreaBoxContextPrivate       SitCellAreaBoxContextPrivate;

struct _SitCellAreaBoxContext
{
  SitCellAreaContext parent_instance;

  SitCellAreaBoxContextPrivate *priv;
};

struct _SitCellAreaBoxContextClass
{
  SitCellAreaContextClass parent_class;

};

GType   _sit_cell_area_box_context_get_type                     (void) G_GNUC_CONST;


/* Create a duplicate of the context */
SitCellAreaBoxContext *_sit_cell_area_box_context_copy          (SitCellAreaBox        *box,
                                                                SitCellAreaBoxContext *box_context);

/* Initialize group array dimensions */
void    _sit_cell_area_box_init_groups                         (SitCellAreaBoxContext *box_context,
                                                                guint                  n_groups,
                                                                gboolean              *expand_groups,
                                                                gboolean              *align_groups);

/* Update cell-group sizes */
void    _sit_cell_area_box_context_push_group_width             (SitCellAreaBoxContext *box_context,
                                                                int                    group_idx,
                                                                int                    minimum_width,
                                                                int                    natural_width);

void    _sit_cell_area_box_context_push_group_height_for_width  (SitCellAreaBoxContext *box_context,
                                                                int                    group_idx,
                                                                int                    for_width,
                                                                int                    minimum_height,
                                                                int                    natural_height);

void    _sit_cell_area_box_context_push_group_height            (SitCellAreaBoxContext *box_context,
                                                                int                    group_idx,
                                                                int                    minimum_height,
                                                                int                    natural_height);

void    _sit_cell_area_box_context_push_group_width_for_height  (SitCellAreaBoxContext *box_context,
                                                                int                    group_idx,
                                                                int                    for_height,
                                                                int                    minimum_width,
                                                                int                    natural_width);

/* Fetch cell-group sizes */
void    _sit_cell_area_box_context_get_group_width              (SitCellAreaBoxContext *box_context,
                                                                int                    group_idx,
                                                                int                   *minimum_width,
                                                                int                   *natural_width);

void    _sit_cell_area_box_context_get_group_height_for_width   (SitCellAreaBoxContext *box_context,
                                                                int                    group_idx,
                                                                int                    for_width,
                                                                int                   *minimum_height,
                                                                int                   *natural_height);

void    _sit_cell_area_box_context_get_group_height             (SitCellAreaBoxContext *box_context,
                                                                int                    group_idx,
                                                                int                   *minimum_height,
                                                                int                   *natural_height);

void    _sit_cell_area_box_context_get_group_width_for_height   (SitCellAreaBoxContext *box_context,
                                                                int                    group_idx,
                                                                int                    for_height,
                                                                int                   *minimum_width,
                                                                int                   *natural_width);

SitRequestedSize *_sit_cell_area_box_context_get_widths         (SitCellAreaBoxContext *box_context,
                                                                int                   *n_widths);
SitRequestedSize *_sit_cell_area_box_context_get_heights        (SitCellAreaBoxContext *box_context,
                                                                int                   *n_heights);

/* Private context/area interaction */
typedef struct {
  int group_idx; /* Groups containing only invisible cells are not allocated */
  int position;  /* Relative group allocation position in the orientation of the box */
  int size;      /* Full allocated size of the cells in this group spacing inclusive */
} SitCellAreaBoxAllocation;

SitCellAreaBoxAllocation *
_sit_cell_area_box_context_get_orientation_allocs (SitCellAreaBoxContext *context,
                                                  int                   *n_allocs);

G_END_DECLS

