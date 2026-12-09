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

/*
 * Private uninstalled header defining things local to X windowing code
 */

#pragma once

#include <sit/display/sitcursor.h>
#include "sitsurface-broadway.h"
#include "sitdisplay-broadway.h"
#include "sitdrawcontext-broadway.h"

#include "sitbroadwaycursor.h"
#include "sitbroadwaysurface.h"

guint32 sit_broadway_display_ensure_texture (SitDisplay *display,
                                             SitTexture *texture);

void sit_broadway_display_flush_in_idle (SitDisplay *display);

void sit_broadway_surface_set_nodes (SitSurface *surface,
                                     GArray *nodes,
                                     GPtrArray *node_textures);

SitDragOperation * _sit_broadway_surface_drag_begin        (SitSurface          *surface,
                                                   SitDevice          *device,
                                                   SitContentProvider *content,
                                                   SitDragAction       actions,
                                                   double              dx,
                                                   double              dy);
void     _sit_broadway_surface_translate          (SitSurface *surface,
                                                   cairo_region_t *area,
                                                   int        dx,
                                                   int        dy);
gboolean _sit_broadway_moveresize_handle_event    (SitDisplay *display,
                                                   BroadwayInputMsg *event);
gboolean _sit_broadway_moveresize_configure_done  (SitDisplay *display,
                                                   SitSurface  *surface);
void     _sit_broadway_roundtrip_notify           (SitSurface  *surface,
                                                   guint32 tag,
                                                   gboolean local_reply);
void     _sit_broadway_surface_grab_check_destroy (SitSurface *surface);
void     _sit_broadway_surface_grab_check_unmap   (SitSurface *surface,
                                                   gulong     serial);

void sit_broadway_surface_move_resize (SitSurface *surface,
                                       int         x,
                                       int         y,
                                       int         width,
                                       int         height);

void _sit_keymap_keys_changed     (SitDisplay      *display);
int  _sit_broadway_get_group_for_state (SitDisplay      *display,
                                        SitModifierType  state);
void _sit_keymap_add_virtual_modifiers_compat (SitKeymap       *keymap,
                                               SitModifierType *modifiers);
gboolean _sit_keymap_key_is_modifier   (SitKeymap       *keymap,
                                        guint            keycode);

void _sit_broadway_display_size_changed (SitDisplay *display,
                                         BroadwayInputScreenResizeNotify *msg);

void _sit_broadway_events_got_input      (SitDisplay *display,
                                          BroadwayInputMsg *message);

void _sit_broadway_display_init_root_window (SitDisplay *display);
SitDisplay * _sit_broadway_display_open (const char *display_name);
void _sit_broadway_display_queue_events (SitDisplay *display);
SitCursor*_sit_broadway_display_get_cursor_for_name (SitDisplay  *display,
                                                     const char *name);
SitCursor *_sit_broadway_display_get_cursor_for_texture (SitDisplay *display,
                                                         SitTexture *texture,
                                                         int         x,
                                                         int         y);
gboolean _sit_broadway_display_supports_cursor_alpha (SitDisplay *display);
gboolean _sit_broadway_display_supports_cursor_color (SitDisplay *display);
void _sit_broadway_display_get_default_cursor_size (SitDisplay *display,
                                                    guint       *width,
                                                    guint       *height);
void _sit_broadway_display_get_maximal_cursor_size (SitDisplay *display,
                                                    guint       *width,
                                                    guint       *height);
SitKeymap* _sit_broadway_display_get_keymap (SitDisplay *display);
void _sit_broadway_display_consume_all_input (SitDisplay *display);
BroadwayInputMsg * _sit_broadway_display_block_for_input (SitDisplay *display,
                                                          char op,
                                                          guint32 serial,
                                                          gboolean remove);

/* Surface methods - testing */
void _sit_broadway_surface_resize_surface        (SitSurface *surface);

void _sit_broadway_cursor_update_theme (SitCursor *cursor);
void _sit_broadway_cursor_display_finalize (SitDisplay *display);

