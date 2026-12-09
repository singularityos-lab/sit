/* SIT - The GIMP Drawing Kit
 * Copyright (C) 2020 Red Hat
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
 *
 */

#pragma once

#if !defined(__SIT_DISPLAY_H_INSIDE__) && !defined(SIT_COMPILATION)
#error "Only <sit/display.h> can be included directly."
#endif

#include <sit/display/sitdisplaytypes.h>
#include <sit/display/sitmonitor.h>

G_BEGIN_DECLS

typedef struct _SitToplevelLayout SitToplevelLayout;

#define SIT_TYPE_TOPLEVEL_LAYOUT (sit_toplevel_layout_get_type ())

SIT_AVAILABLE_IN_ALL
GType                   sit_toplevel_layout_get_type    (void);

SIT_AVAILABLE_IN_ALL
SitToplevelLayout *     sit_toplevel_layout_new         (void);

SIT_AVAILABLE_IN_ALL
SitToplevelLayout *     sit_toplevel_layout_ref         (SitToplevelLayout *layout);

SIT_AVAILABLE_IN_ALL
void                    sit_toplevel_layout_unref       (SitToplevelLayout *layout);

SIT_AVAILABLE_IN_ALL
SitToplevelLayout *     sit_toplevel_layout_copy        (SitToplevelLayout *layout);

SIT_AVAILABLE_IN_ALL
gboolean                sit_toplevel_layout_equal       (SitToplevelLayout *layout,
                                                         SitToplevelLayout *other);

SIT_AVAILABLE_IN_ALL
void                    sit_toplevel_layout_set_maximized (SitToplevelLayout *layout,
                                                           gboolean           maximized);
SIT_AVAILABLE_IN_ALL
void                    sit_toplevel_layout_set_fullscreen (SitToplevelLayout *layout,
                                                            gboolean           fullscreen,
                                                            SitMonitor        *monitor);

SIT_AVAILABLE_IN_ALL
gboolean                sit_toplevel_layout_get_maximized (SitToplevelLayout *layout,
                                                           gboolean          *maximized);

SIT_AVAILABLE_IN_ALL
gboolean                sit_toplevel_layout_get_fullscreen (SitToplevelLayout *layout,
                                                            gboolean          *fullscreen);

SIT_AVAILABLE_IN_ALL
SitMonitor *            sit_toplevel_layout_get_fullscreen_monitor (SitToplevelLayout *layout);

SIT_AVAILABLE_IN_ALL
void                    sit_toplevel_layout_set_resizable (SitToplevelLayout *layout,
                                                           gboolean           resizable);

SIT_AVAILABLE_IN_ALL
gboolean                sit_toplevel_layout_get_resizable (SitToplevelLayout *layout);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitToplevelLayout, sit_toplevel_layout_unref)

G_END_DECLS

