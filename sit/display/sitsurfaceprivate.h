/* SIT - The GIMP Drawing Kit
 * Copyright (C) 2019 Red Hat, Inc.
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

/* Uninstalled header defining types and functions internal to SIT */

#pragma once

#include "sitdisplayenumtypes.h"
#include "sitmemoryformatprivate.h"
#include "sitsurface.h"
#include "sittoplevel.h"
#include <graphene.h>

G_BEGIN_DECLS

typedef struct _SitSubsurface SitSubsurface;

typedef struct _SitRenderNode SitRenderNode;

struct _SitSurface
{
  GObject parent_instance;

  SitDisplay *display;

  SitSurface *transient_for; /* for toplevels */
  SitSurface *parent;        /* for popups */
  GList *children;           /* popups */

  guint set_is_mapped_source_id;
  gboolean pending_is_mapped;
  gboolean is_mapped;

  int x;
  int y;

  SitGLContext *gl_paint_context;

  cairo_region_t *update_area;
  guint update_freeze_count;
  SitFrameClockPhase pending_phases;

  SitToplevelState pending_set_flags;
  SitToplevelState pending_unset_flags;
  SitToplevelState state;

  guint8 resize_count;

  guint8 alpha;
  guint8 fullscreen_mode;

  guint modal_hint : 1;
  guint destroyed : 2;
  guint frame_clock_events_paused : 1;
  guint autohide : 1;
  guint shortcuts_inhibited : 1;
  guint request_motion : 1;
  guint has_pointer : 1;
  guint is_srgb : 1;

  guint request_motion_id;

  struct {
    SitGravity surface_anchor;
    SitGravity rect_anchor;
  } popup;

  guint update_and_descendants_freeze_count;

  int width, height;

  SitCursor *cursor;
  GHashTable *device_cursor;

  cairo_region_t *input_region;

  GList *devices_inside;

  SitFrameClock *frame_clock; /* NULL to use from parent or default */

  SitDrawContext *paint_context;

  SitSeat *current_shortcuts_inhibited_seat;

  GPtrArray *subsurfaces;

  /* We keep the subsurfaces above and below the surface in two linked
   * lists, which start here.
   */
  SitSubsurface *subsurfaces_above;
  SitSubsurface *subsurfaces_below;
};

struct _SitSurfaceClass
{
  GObjectClass parent_class;

  void         (* hide)                 (SitSurface      *surface);
  void         (* get_geometry)         (SitSurface      *surface,
                                         int             *x,
                                         int             *y,
                                         int             *width,
                                         int             *height);
  void         (* get_root_coords)      (SitSurface      *surface,
                                         int              x,
                                         int              y,
                                         int             *root_x,
                                         int             *root_y);
  gboolean     (* get_device_state)     (SitSurface      *surface,
                                         SitDevice       *device,
                                         double          *x,
                                         double          *y,
                                         SitModifierType *mask);
  void         (* set_input_region)     (SitSurface      *surface,
                                         cairo_region_t  *shape_region);

  /* Called to do the windowing system specific part of sit_surface_destroy(),
   *
   * surface: The window being destroyed
   * foreign_destroy: If TRUE, the surface or a parent was destroyed by some
   *     external agency. The surface has already been destroyed and no
   *     windowing system calls should be made. (This may never happen
   *     for some windowing systems.)
   */
  void         (* destroy)              (SitSurface       *surface,
                                         gboolean         foreign_destroy);


  /* optional */
  gboolean     (* beep)                 (SitSurface       *surface);

  void         (* destroy_notify)       (SitSurface *surface);
  SitDragOperation *    (* drag_begin)           (SitSurface         *surface,
                                         SitDevice          *device,
                                         SitContentProvider *content,
                                         SitDragAction       actions,
                                         double              dx,
                                         double              dy);

  double       (* get_scale)              (SitSurface      *surface);
  /* see docs for sit_draw_context_get_buffer_size() */
  void         (* get_buffer_size)        (SitSurface      *surface,
                                           SitDrawContext  *context,
                                           guint           *out_width,
                                           guint           *out_height);

  void         (* set_opaque_region)      (SitSurface      *surface,
                                           cairo_region_t *region);
  void         (* request_layout)         (SitSurface     *surface);
  gboolean     (* compute_size)           (SitSurface     *surface);

  SitSubsurface *
               (* create_subsurface)      (SitSurface          *surface);
};

#define SIT_SURFACE_DESTROYED(d) (((SitSurface *)(d))->destroyed)

#define SIT_SURFACE_IS_MAPPED(surface) ((surface)->pending_is_mapped)

void sit_surface_set_state (SitSurface      *surface,
                            SitToplevelState  new_state);

void sit_surface_set_is_mapped (SitSurface *surface,
                                gboolean    is_mapped);

SitMonitor * sit_surface_get_layout_monitor (SitSurface      *surface,
                                             SitPopupLayout  *layout,
                                             void           (*get_bounds) (SitMonitor   *monitor,
                                                                           SitRectangle *bounds));

void sit_surface_layout_popup_helper (SitSurface     *surface,
                                      int             width,
                                      int             height,
                                      int             shadow_left,
                                      int             shadow_right,
                                      int             shadow_top,
                                      int             shadow_bottom,
                                      SitMonitor     *monitor,
                                      SitRectangle   *bounds,
                                      SitPopupLayout *layout,
                                      SitRectangle   *out_final_rect);

static inline SitGravity
sit_gravity_flip_horizontally (SitGravity anchor)
{
  switch (anchor)
    {
    default:
    case SIT_GRAVITY_STATIC:
    case SIT_GRAVITY_NORTH_WEST:
      return SIT_GRAVITY_NORTH_EAST;
    case SIT_GRAVITY_NORTH:
      return SIT_GRAVITY_NORTH;
    case SIT_GRAVITY_NORTH_EAST:
      return SIT_GRAVITY_NORTH_WEST;
    case SIT_GRAVITY_WEST:
      return SIT_GRAVITY_EAST;
    case SIT_GRAVITY_CENTER:
      return SIT_GRAVITY_CENTER;
    case SIT_GRAVITY_EAST:
      return SIT_GRAVITY_WEST;
    case SIT_GRAVITY_SOUTH_WEST:
      return SIT_GRAVITY_SOUTH_EAST;
    case SIT_GRAVITY_SOUTH:
      return SIT_GRAVITY_SOUTH;
    case SIT_GRAVITY_SOUTH_EAST:
      return SIT_GRAVITY_SOUTH_WEST;
    }

  g_assert_not_reached ();
}

static inline SitGravity
sit_gravity_flip_vertically (SitGravity anchor)
{
  switch (anchor)
    {
    default:
    case SIT_GRAVITY_STATIC:
    case SIT_GRAVITY_NORTH_WEST:
      return SIT_GRAVITY_SOUTH_WEST;
    case SIT_GRAVITY_NORTH:
      return SIT_GRAVITY_SOUTH;
    case SIT_GRAVITY_NORTH_EAST:
      return SIT_GRAVITY_SOUTH_EAST;
    case SIT_GRAVITY_WEST:
      return SIT_GRAVITY_WEST;
    case SIT_GRAVITY_CENTER:
      return SIT_GRAVITY_CENTER;
    case SIT_GRAVITY_EAST:
      return SIT_GRAVITY_EAST;
    case SIT_GRAVITY_SOUTH_WEST:
      return SIT_GRAVITY_NORTH_WEST;
    case SIT_GRAVITY_SOUTH:
      return SIT_GRAVITY_NORTH;
    case SIT_GRAVITY_SOUTH_EAST:
      return SIT_GRAVITY_NORTH_EAST;
    }

  g_assert_not_reached ();
}

void       _sit_surface_destroy           (SitSurface           *surface,
                                           gboolean               foreign_destroy);
void       sit_surface_invalidate_rect    (SitSurface            *surface,
                                           const SitRectangle    *rect);
void       sit_surface_invalidate_region  (SitSurface            *surface,
                                           const cairo_region_t  *region);
void       _sit_surface_clear_update_area (SitSurface            *surface);
void       _sit_surface_update_size       (SitSurface            *surface);
void       sit_surface_set_opaque_rect    (SitSurface            *self,
                                           const graphene_rect_t *rect);
gboolean   sit_surface_is_opaque          (SitSurface            *self);

SitGLContext * sit_surface_get_paint_gl_context (SitSurface *surface,
                                                 GError   **error);

gboolean sit_surface_handle_event (SitEvent       *event);
SitSeat * sit_surface_get_seat_from_event (SitSurface *surface,
                                           SitEvent    *event);

void       sit_surface_enter_monitor (SitSurface *surface,
                                      SitMonitor *monitor);
void       sit_surface_leave_monitor (SitSurface *surface,
                                      SitMonitor *monitor);

void sit_surface_destroy_notify       (SitSurface *surface);

void sit_synthesize_surface_state (SitSurface     *surface,
                                   SitToplevelState unset_flags,
                                   SitToplevelState set_flags);

void sit_surface_get_root_coords (SitSurface *surface,
                                  int         x,
                                  int         y,
                                  int        *root_x,
                                  int        *root_y);
void sit_surface_get_origin      (SitSurface *surface,
                                  int        *x,
                                  int        *y);


void sit_surface_get_geometry (SitSurface *surface,
                               int        *x,
                               int        *y,
                               int        *width,
                               int        *height);

void                    sit_surface_set_frame_clock             (SitSurface             *surface,
                                                                 SitFrameClock          *clock);
gboolean                sit_surface_get_gl_is_srgb              (SitSurface             *self);

void                    sit_surface_set_widget                  (SitSurface             *self,
                                                                 gpointer                widget);
gpointer                sit_surface_get_widget                  (SitSurface             *self);

void                    sit_surface_freeze_updates              (SitSurface             *surface);
void                    sit_surface_thaw_updates                (SitSurface             *surface);


typedef enum
{
  SIT_HINT_MIN_SIZE    = 1 << 1,
  SIT_HINT_MAX_SIZE    = 1 << 2,
} SitSurfaceHints;

typedef struct _SitGeometry SitGeometry;

struct _SitGeometry
{
  int min_width;
  int min_height;
  int max_width;
  int max_height;
};

void       sit_surface_constrain_size      (SitGeometry    *geometry,
                                            SitSurfaceHints  flags,
                                            int             width,
                                            int             height,
                                            int            *new_width,
                                            int            *new_height);

void       sit_surface_queue_state_change  (SitSurface       *surface,
                                            SitToplevelState  unset_flags,
                                            SitToplevelState  set_flags);

void       sit_surface_apply_state_change  (SitSurface       *surface);

SIT_AVAILABLE_IN_ALL
void           sit_surface_request_motion (SitSurface *surface);

gboolean       sit_surface_supports_edge_constraints    (SitSurface *surface);

SitSubsurface * sit_surface_create_subsurface  (SitSurface          *surface);
gsize           sit_surface_get_n_subsurfaces  (SitSurface          *surface);
SitSubsurface * sit_surface_get_subsurface     (SitSurface          *surface,
                                                gsize                idx);

SitColorState *         sit_surface_get_color_state                     (SitSurface             *surface);
void                    sit_surface_set_color_state                     (SitSurface             *surface,
                                                                         SitColorState          *color_state);
void                    sit_surface_set_attached_context                (SitSurface             *self,
                                                                         SitDrawContext         *context);
SitDrawContext *        sit_surface_get_attached_context                (SitSurface             *self);

G_END_DECLS
