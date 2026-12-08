/* sitcellrenderer.h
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

#include <sit/deprecated/sitcelleditable.h>

G_BEGIN_DECLS


/**
 * SitCellRendererState:
 * @SIT_CELL_RENDERER_SELECTED: The cell is currently selected, and
 *  probably has a selection colored background to render to.
 * @SIT_CELL_RENDERER_PRELIT: The mouse is hovering over the cell.
 * @SIT_CELL_RENDERER_INSENSITIVE: The cell is drawn in an insensitive manner
 * @SIT_CELL_RENDERER_SORTED: The cell is in a sorted row
 * @SIT_CELL_RENDERER_FOCUSED: The cell is in the focus row.
 * @SIT_CELL_RENDERER_EXPANDABLE: The cell is in a row that can be expanded
 * @SIT_CELL_RENDERER_EXPANDED: The cell is in a row that is expanded
 *
 * Tells how a cell is to be rendered.
 *
 * Deprecated: 4.20: There is no replacement.
 */
typedef enum
{
  SIT_CELL_RENDERER_SELECTED    = 1 << 0,
  SIT_CELL_RENDERER_PRELIT      = 1 << 1,
  SIT_CELL_RENDERER_INSENSITIVE = 1 << 2,
  /* this flag means the cell is in the sort column/row */
  SIT_CELL_RENDERER_SORTED      = 1 << 3,
  SIT_CELL_RENDERER_FOCUSED     = 1 << 4,
  SIT_CELL_RENDERER_EXPANDABLE  = 1 << 5,
  SIT_CELL_RENDERER_EXPANDED    = 1 << 6
} SitCellRendererState;

/**
 * SitCellRendererMode:
 * @SIT_CELL_RENDERER_MODE_INERT: The cell is just for display
 *  and cannot be interacted with.  Note that this doesn’t mean that eg. the
 *  row being drawn can’t be selected -- just that a particular element of
 *  it cannot be individually modified.
 * @SIT_CELL_RENDERER_MODE_ACTIVATABLE: The cell can be clicked.
 * @SIT_CELL_RENDERER_MODE_EDITABLE: The cell can be edited or otherwise modified.
 *
 * Identifies how the user can interact with a particular cell.
 *
 * Deprecated: 4.20: There is no replacement.
 */
typedef enum
{
  SIT_CELL_RENDERER_MODE_INERT,
  SIT_CELL_RENDERER_MODE_ACTIVATABLE,
  SIT_CELL_RENDERER_MODE_EDITABLE
} SitCellRendererMode;

#define SIT_TYPE_CELL_RENDERER		  (sit_cell_renderer_get_type ())
#define SIT_CELL_RENDERER(obj)		  (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_CELL_RENDERER, SitCellRenderer))
#define SIT_CELL_RENDERER_CLASS(klass)	  (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_CELL_RENDERER, SitCellRendererClass))
#define SIT_IS_CELL_RENDERER(obj)	  (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_CELL_RENDERER))
#define SIT_IS_CELL_RENDERER_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_CELL_RENDERER))
#define SIT_CELL_RENDERER_GET_CLASS(obj)  (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_CELL_RENDERER, SitCellRendererClass))

typedef struct _SitCellRenderer              SitCellRenderer;
typedef struct _SitCellRendererPrivate       SitCellRendererPrivate;
typedef struct _SitCellRendererClass         SitCellRendererClass;
typedef struct _SitCellRendererClassPrivate  SitCellRendererClassPrivate;

struct _SitCellRenderer
{
  GInitiallyUnowned parent_instance;

  /*< private >*/
  SitCellRendererPrivate *priv;
};

/**
 * SitCellRendererClass:
 * @get_request_mode: Called to gets whether the cell renderer prefers
 *    a height-for-width layout or a width-for-height layout.
 * @get_preferred_width: Called to get a renderer’s natural width.
 * @get_preferred_height_for_width: Called to get a renderer’s natural height for width.
 * @get_preferred_height: Called to get a renderer’s natural height.
 * @get_preferred_width_for_height: Called to get a renderer’s natural width for height.
 * @get_aligned_area: Called to get the aligned area used by @cell inside @cell_area.
 * @snapshot: Called to snapshot the content of the `SitCellRenderer`.
 * @activate: Called to activate the content of the `SitCellRenderer`.
 * @start_editing: Called to initiate editing the content of the `SitCellRenderer`.
 * @editing_canceled: Signal gets emitted when the user cancels the process of editing a cell.
 * @editing_started: Signal gets emitted when a cell starts to be edited.
 */
struct _SitCellRendererClass
{
  /*< private >*/
  GInitiallyUnownedClass parent_class;

  /*< public >*/

  /* vtable - not signals */
  SitSizeRequestMode (* get_request_mode)                (SitCellRenderer      *cell);
  void               (* get_preferred_width)             (SitCellRenderer      *cell,
                                                          SitWidget            *widget,
                                                          int                  *minimum_size,
                                                          int                  *natural_size);
  void               (* get_preferred_height_for_width)  (SitCellRenderer      *cell,
                                                          SitWidget            *widget,
                                                          int                   width,
                                                          int                  *minimum_height,
                                                          int                  *natural_height);
  void               (* get_preferred_height)            (SitCellRenderer      *cell,
                                                          SitWidget            *widget,
                                                          int                  *minimum_size,
                                                          int                  *natural_size);
  void               (* get_preferred_width_for_height)  (SitCellRenderer      *cell,
                                                          SitWidget            *widget,
                                                          int                   height,
                                                          int                  *minimum_width,
                                                          int                  *natural_width);
  void               (* get_aligned_area)                (SitCellRenderer      *cell,
                                                          SitWidget            *widget,
							  SitCellRendererState  flags,
                                                          const SitRectangle   *cell_area,
                                                          SitRectangle         *aligned_area);
  void               (* snapshot)                        (SitCellRenderer      *cell,
                                                          SitSnapshot          *snapshot,
                                                          SitWidget            *widget,
                                                          const SitRectangle   *background_area,
                                                          const SitRectangle   *cell_area,
                                                          SitCellRendererState  flags);
  gboolean           (* activate)                        (SitCellRenderer      *cell,
                                                          SitEvent             *event,
                                                          SitWidget            *widget,
                                                          const char           *path,
                                                          const SitRectangle   *background_area,
                                                          const SitRectangle   *cell_area,
                                                          SitCellRendererState  flags);
  SitCellEditable *  (* start_editing)                   (SitCellRenderer      *cell,
                                                          SitEvent             *event,
                                                          SitWidget            *widget,
                                                          const char           *path,
                                                          const SitRectangle   *background_area,
                                                          const SitRectangle   *cell_area,
                                                          SitCellRendererState  flags);

  /* Signals */
  void (* editing_canceled) (SitCellRenderer *cell);
  void (* editing_started)  (SitCellRenderer *cell,
			     SitCellEditable *editable,
			     const char      *path);

  /*< private >*/
  gpointer padding[8];
};

SIT_AVAILABLE_IN_ALL
GType              sit_cell_renderer_get_type       (void) G_GNUC_CONST;

SIT_DEPRECATED_IN_4_10
SitSizeRequestMode sit_cell_renderer_get_request_mode               (SitCellRenderer    *cell);
SIT_DEPRECATED_IN_4_10
void               sit_cell_renderer_get_preferred_width            (SitCellRenderer    *cell,
                                                                     SitWidget          *widget,
                                                                     int                *minimum_size,
                                                                     int                *natural_size);
SIT_DEPRECATED_IN_4_10
void               sit_cell_renderer_get_preferred_height_for_width (SitCellRenderer    *cell,
                                                                     SitWidget          *widget,
                                                                     int                 width,
                                                                     int                *minimum_height,
                                                                     int                *natural_height);
SIT_DEPRECATED_IN_4_10
void               sit_cell_renderer_get_preferred_height           (SitCellRenderer    *cell,
                                                                     SitWidget          *widget,
                                                                     int                *minimum_size,
                                                                     int                *natural_size);
SIT_DEPRECATED_IN_4_10
void               sit_cell_renderer_get_preferred_width_for_height (SitCellRenderer    *cell,
                                                                     SitWidget          *widget,
                                                                     int                 height,
                                                                     int                *minimum_width,
                                                                     int                *natural_width);
SIT_DEPRECATED_IN_4_10
void               sit_cell_renderer_get_preferred_size             (SitCellRenderer    *cell,
                                                                     SitWidget          *widget,
                                                                     SitRequisition     *minimum_size,
                                                                     SitRequisition     *natural_size);
SIT_DEPRECATED_IN_4_10
void               sit_cell_renderer_get_aligned_area               (SitCellRenderer    *cell,
								     SitWidget          *widget,
								     SitCellRendererState flags,
								     const SitRectangle *cell_area,
								     SitRectangle       *aligned_area);
SIT_DEPRECATED_IN_4_10
void             sit_cell_renderer_snapshot       (SitCellRenderer      *cell,
                                                   SitSnapshot          *snapshot,
						   SitWidget            *widget,
						   const SitRectangle   *background_area,
						   const SitRectangle   *cell_area,
						   SitCellRendererState  flags);
SIT_DEPRECATED_IN_4_10
gboolean         sit_cell_renderer_activate       (SitCellRenderer      *cell,
						   SitEvent             *event,
						   SitWidget            *widget,
						   const char           *path,
						   const SitRectangle   *background_area,
						   const SitRectangle   *cell_area,
						   SitCellRendererState  flags);
SIT_DEPRECATED_IN_4_10
SitCellEditable *sit_cell_renderer_start_editing  (SitCellRenderer      *cell,
						   SitEvent             *event,
						   SitWidget            *widget,
						   const char           *path,
						   const SitRectangle   *background_area,
						   const SitRectangle   *cell_area,
						   SitCellRendererState  flags);

SIT_DEPRECATED_IN_4_10
void             sit_cell_renderer_set_fixed_size (SitCellRenderer      *cell,
						   int                   width,
						   int                   height);
SIT_DEPRECATED_IN_4_10
void             sit_cell_renderer_get_fixed_size (SitCellRenderer      *cell,
						   int                  *width,
						   int                  *height);

SIT_DEPRECATED_IN_4_10
void             sit_cell_renderer_set_alignment  (SitCellRenderer      *cell,
                                                   float                 xalign,
                                                   float                 yalign);
SIT_DEPRECATED_IN_4_10
void             sit_cell_renderer_get_alignment  (SitCellRenderer      *cell,
                                                   float                *xalign,
                                                   float                *yalign);

SIT_DEPRECATED_IN_4_10
void             sit_cell_renderer_set_padding    (SitCellRenderer      *cell,
                                                   int                   xpad,
                                                   int                   ypad);
SIT_DEPRECATED_IN_4_10
void             sit_cell_renderer_get_padding    (SitCellRenderer      *cell,
                                                   int                  *xpad,
                                                   int                  *ypad);

SIT_DEPRECATED_IN_4_10
void             sit_cell_renderer_set_visible    (SitCellRenderer      *cell,
                                                   gboolean              visible);
SIT_DEPRECATED_IN_4_10
gboolean         sit_cell_renderer_get_visible    (SitCellRenderer      *cell);

SIT_DEPRECATED_IN_4_10
void             sit_cell_renderer_set_sensitive  (SitCellRenderer      *cell,
                                                   gboolean              sensitive);
SIT_DEPRECATED_IN_4_10
gboolean         sit_cell_renderer_get_sensitive  (SitCellRenderer      *cell);

SIT_DEPRECATED_IN_4_10
gboolean         sit_cell_renderer_is_activatable (SitCellRenderer      *cell);

SIT_DEPRECATED_IN_4_10
void             sit_cell_renderer_set_is_expander (SitCellRenderer     *cell,
                                                    gboolean             is_expander);
SIT_DEPRECATED_IN_4_10
gboolean         sit_cell_renderer_get_is_expander (SitCellRenderer     *cell);

SIT_DEPRECATED_IN_4_10
void             sit_cell_renderer_set_is_expanded (SitCellRenderer     *cell,
                                                    gboolean             is_expanded);
SIT_DEPRECATED_IN_4_10
gboolean         sit_cell_renderer_get_is_expanded (SitCellRenderer     *cell);




/* For use by cell renderer implementations only */
SIT_DEPRECATED_IN_4_10
void             sit_cell_renderer_stop_editing   (SitCellRenderer      *cell,
                                                   gboolean              canceled);


void            _sit_cell_renderer_calc_offset    (SitCellRenderer      *cell,
                                                   const SitRectangle   *cell_area,
                                                   SitTextDirection      direction,
                                                   int                   width,
                                                   int                   height,
                                                   int                  *x_offset,
                                                   int                  *y_offset);

SIT_DEPRECATED_IN_4_10
SitStateFlags   sit_cell_renderer_get_state       (SitCellRenderer      *cell,
                                                   SitWidget            *widget,
                                                   SitCellRendererState  cell_state);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitCellRenderer, g_object_unref)

G_END_DECLS

