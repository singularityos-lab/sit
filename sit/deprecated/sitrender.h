/* GTK - The GIMP Toolkit
 * Copyright (C) 2010 Carlos Garnacho <carlosg@gnome.org>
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

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <cairo.h>
#include <pango/pango.h>
#include <sit/display.h>

#include <sit/sitenums.h>
#include <sit/sittypes.h>
#include <sit/render/sitrendersnapshot.h>

G_BEGIN_DECLS

SIT_DEPRECATED_IN_4_10
void        sit_render_check       (SitStyleContext     *context,
                                    cairo_t             *cr,
                                    double               x,
                                    double               y,
                                    double               width,
                                    double               height);
SIT_DEPRECATED_IN_4_10
void        sit_render_option      (SitStyleContext     *context,
                                    cairo_t             *cr,
                                    double               x,
                                    double               y,
                                    double               width,
                                    double               height);
SIT_DEPRECATED_IN_4_10
void        sit_render_arrow       (SitStyleContext     *context,
                                    cairo_t             *cr,
                                    double               angle,
                                    double               x,
                                    double               y,
                                    double               size);
SIT_DEPRECATED_IN_4_10
void        sit_render_background  (SitStyleContext     *context,
                                    cairo_t             *cr,
                                    double               x,
                                    double               y,
                                    double               width,
                                    double               height);

SIT_DEPRECATED_IN_4_10
void        sit_render_frame       (SitStyleContext     *context,
                                    cairo_t             *cr,
                                    double               x,
                                    double               y,
                                    double               width,
                                    double               height);
SIT_DEPRECATED_IN_4_10
void        sit_render_expander    (SitStyleContext     *context,
                                    cairo_t             *cr,
                                    double               x,
                                    double               y,
                                    double               width,
                                    double               height);
SIT_DEPRECATED_IN_4_10
void        sit_render_focus       (SitStyleContext     *context,
                                    cairo_t             *cr,
                                    double               x,
                                    double               y,
                                    double               width,
                                    double               height);
SIT_DEPRECATED_IN_4_10
void        sit_render_layout      (SitStyleContext     *context,
                                    cairo_t             *cr,
                                    double               x,
                                    double               y,
                                    PangoLayout         *layout);
SIT_DEPRECATED_IN_4_10
void        sit_render_line        (SitStyleContext     *context,
                                    cairo_t             *cr,
                                    double               x0,
                                    double               y0,
                                    double               x1,
                                    double               y1);
SIT_DEPRECATED_IN_4_10
void        sit_render_handle      (SitStyleContext     *context,
                                    cairo_t             *cr,
                                    double               x,
                                    double               y,
                                    double               width,
                                    double               height);
SIT_DEPRECATED_IN_4_10
void        sit_render_activity    (SitStyleContext     *context,
                                    cairo_t             *cr,
                                    double               x,
                                    double               y,
                                    double               width,
                                    double               height);
SIT_DEPRECATED_IN_4_10
void        sit_render_icon        (SitStyleContext     *context,
                                    cairo_t             *cr,
                                    SitTexture          *texture,
                                    double               x,
                                    double               y);

SIT_DEPRECATED_IN_4_10
void            sit_snapshot_render_background          (SitSnapshot            *snapshot,
                                                         SitStyleContext        *context,
                                                         double                  x,
                                                         double                  y,
                                                         double                  width,
                                                         double                  height);
SIT_DEPRECATED_IN_4_10
void            sit_snapshot_render_frame               (SitSnapshot            *snapshot,
                                                         SitStyleContext        *context,
                                                         double                  x,
                                                         double                  y,
                                                         double                  width,
                                                         double                  height);
SIT_DEPRECATED_IN_4_10
void            sit_snapshot_render_focus               (SitSnapshot            *snapshot,
                                                         SitStyleContext        *context,
                                                         double                  x,
                                                         double                  y,
                                                         double                  width,
                                                         double                  height);
SIT_DEPRECATED_IN_4_10
void            sit_snapshot_render_layout              (SitSnapshot            *snapshot,
                                                         SitStyleContext        *context,
                                                         double                  x,
                                                         double                  y,
                                                         PangoLayout            *layout);
SIT_DEPRECATED_IN_4_10
void            sit_snapshot_render_insertion_cursor    (SitSnapshot            *snapshot,
                                                         SitStyleContext        *context,
                                                         double                  x,
                                                         double                  y,
                                                         PangoLayout            *layout,
                                                         int                     index,
                                                         PangoDirection          direction);

G_END_DECLS

