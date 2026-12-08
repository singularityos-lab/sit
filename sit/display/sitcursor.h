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

#if !defined (__SIT_DISPLAY_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/display.h> can be included directly."
#endif

#include <sit/display/sitdisplaytypes.h>

G_BEGIN_DECLS

#define SIT_TYPE_CURSOR              (sit_cursor_get_type ())
#define SIT_CURSOR(object)           (G_TYPE_CHECK_INSTANCE_CAST ((object), SIT_TYPE_CURSOR, SitCursor))
#define SIT_IS_CURSOR(object)        (G_TYPE_CHECK_INSTANCE_TYPE ((object), SIT_TYPE_CURSOR))

/* Cursors
 */

SIT_AVAILABLE_IN_ALL
GType      sit_cursor_get_type           (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitCursor* sit_cursor_new_from_texture   (SitTexture      *texture,
                                          int              hotspot_x,
                                          int              hotspot_y,
                                          SitCursor       *fallback);
SIT_AVAILABLE_IN_ALL
SitCursor*  sit_cursor_new_from_name     (const char      *name,
                                          SitCursor       *fallback);

/**
 * SitCursorGetTextureCallback:
 * @cursor: the `SitCursor`
 * @cursor_size: the nominal cursor size, in application pixels
 * @scale: the device scale
 * @width: (out): return location for the actual cursor width,
 *   in application pixels
 * @height: (out): return location for the actual cursor height,
 *   in application pixels
 * @hotspot_x: (out): return location for the hotspot X position,
 *   in application pixels
 * @hotspot_y: (out): return location for the hotspot Y position,
 *   in application pixels
 * @data: User data for the callback
 *
 * The type of callback used by a dynamic `SitCursor` to generate
 * a texture for the cursor image at the given @cursor_size
 * and @scale.
 *
 * The actual cursor size in application pixels may be different
 * from @cursor_size x @cursor_size, and will be returned in
 * @width, @height. The returned texture should have a size that
 * corresponds to the actual cursor size, in device pixels (i.e.
 * application pixels, multiplied by @scale).
 *
 * This function may fail and return `NULL`, in which case
 * the fallback cursor will be used.
 *
 * Returns: (nullable) (transfer full): the cursor image, or
 *   `NULL` if none could be produced.
 */
typedef SitTexture * (* SitCursorGetTextureCallback) (SitCursor   *cursor,
                                                      int          cursor_size,
                                                      double       scale,
                                                      int         *width,
                                                      int         *height,
                                                      int         *hotspot_x,
                                                      int         *hotspot_y,
                                                      gpointer     data);

SIT_AVAILABLE_IN_4_16
SitCursor * sit_cursor_new_from_callback (SitCursorGetTextureCallback  callback,
                                          gpointer                     data,
                                          GDestroyNotify               destroy,
                                          SitCursor                   *fallback);

SIT_AVAILABLE_IN_ALL
SitCursor * sit_cursor_get_fallback      (SitCursor       *cursor);
SIT_AVAILABLE_IN_ALL
const char *sit_cursor_get_name          (SitCursor       *cursor);
SIT_AVAILABLE_IN_ALL
SitTexture *sit_cursor_get_texture       (SitCursor       *cursor);
SIT_AVAILABLE_IN_ALL
int         sit_cursor_get_hotspot_x     (SitCursor       *cursor);
SIT_AVAILABLE_IN_ALL
int         sit_cursor_get_hotspot_y     (SitCursor       *cursor);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitCursor, g_object_unref)

G_END_DECLS

