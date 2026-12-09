/* SIT - The GIMP Drawing Kit
 * Copyright (C) 1995-1997 Peter Mattis, Spencer Kimball and Josh MacDonald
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

/*
 * Modified by the GTK+ Team and others 1997-2000.  See the AUTHORS
 * file for a list of people on the GTK+ Team.  See the ChangeLog
 * files for a list of changes.  These files are distributed with
 * SIT at ftp://ftp.gtk.org/pub/gtk/. 
 */

#pragma once

#include <sit/display/sitsurfaceprivate.h>
#include "sitbroadwaysurface.h"

G_BEGIN_DECLS

/* Surface implementation for Broadway
 */

GType sit_broadway_toplevel_get_type (void) G_GNUC_CONST;
GType sit_broadway_popup_get_type (void) G_GNUC_CONST;
GType sit_broadway_drag_surface_get_type (void) G_GNUC_CONST;

#define SIT_TYPE_BROADWAY_TOPLEVEL (sit_broadway_toplevel_get_type ())
#define SIT_TYPE_BROADWAY_POPUP (sit_broadway_popup_get_type ())
#define SIT_TYPE_BROADWAY_DRAG_SURFACE (sit_broadway_drag_surface_get_type ())

struct _SitBroadwaySurface
{
  SitSurface parent_instance;

  SitCursor *cursor;

  int id;

  gboolean visible;
  gboolean maximized;
  int transient_for;

  int pre_maximize_x;
  int pre_maximize_y;
  int pre_maximize_width;
  int pre_maximize_height;

  gint64 pending_frame_counter;

  gboolean dirty;
  gboolean last_synced;
  gboolean modal_hint;

  SitGeometry geometry_hints;
  SitSurfaceHints geometry_hints_mask;

  GArray *node_data;
  GPtrArray *node_data_textures;

  int root_x;
  int root_y;

  int shadow_left;
  int shadow_right;
  int shadow_top;
  int shadow_bottom;

  int last_computed_width;
  int last_computed_height;

  guint compute_size_source_id;

  gboolean resizible;
};

struct _SitBroadwaySurfaceClass
{
  SitSurfaceClass parent_class;
};

GType sit_surface_broadway_get_type (void);

G_END_DECLS

