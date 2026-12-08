/* SIT - The GIMP Drawing Kit
 *
 * sitdrawcontext.h: base class for rendering system support
 *
 * Copyright © 2016  Benjamin Otte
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

#if !defined (__SIT_DISPLAY_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/display.h> can be included directly."
#endif

#include <sit/display/sitdisplaytypes.h>

G_BEGIN_DECLS

#define SIT_TYPE_DRAW_CONTEXT             (sit_draw_context_get_type ())
#define SIT_DRAW_CONTEXT(obj)             (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_DRAW_CONTEXT, SitDrawContext))
#define SIT_IS_DRAW_CONTEXT(obj)          (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_DRAW_CONTEXT))

SIT_AVAILABLE_IN_ALL
GType sit_draw_context_get_type (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitDisplay *            sit_draw_context_get_display            (SitDrawContext         *context);
SIT_AVAILABLE_IN_ALL
SitSurface *            sit_draw_context_get_surface            (SitDrawContext         *context);

SIT_DEPRECATED_IN_4_16
void                    sit_draw_context_begin_frame            (SitDrawContext         *context,
                                                                 const cairo_region_t   *region);
SIT_DEPRECATED_IN_4_16
void                    sit_draw_context_end_frame              (SitDrawContext         *context);

SIT_DEPRECATED_IN_4_16
gboolean                sit_draw_context_is_in_frame            (SitDrawContext         *context);
SIT_DEPRECATED_IN_4_16
const cairo_region_t *  sit_draw_context_get_frame_region       (SitDrawContext         *context);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitDrawContext, g_object_unref)

G_END_DECLS

