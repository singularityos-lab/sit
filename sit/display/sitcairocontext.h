/* SIT - The GIMP Drawing Kit
 *
 * sitcairocontext.h:  specific Cairo wrappers
 *
 * Copyright © 2018  Benjamin Otte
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

#define SIT_TYPE_CAIRO_CONTEXT             (sit_cairo_context_get_type ())
#define SIT_CAIRO_CONTEXT(obj)             (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_CAIRO_CONTEXT, SitCairoContext))
#define SIT_IS_CAIRO_CONTEXT(obj)          (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_CAIRO_CONTEXT))

#define SIT_CAIRO_ERROR                    (sit_cairo_error_quark ())

SIT_AVAILABLE_IN_ALL
GType                   sit_cairo_context_get_type                      (void) G_GNUC_CONST;

SIT_DEPRECATED_IN_4_18_FOR(sit_cairo_node_get_draw_context)
cairo_t *               sit_cairo_context_cairo_create                  (SitCairoContext        *self);

G_END_DECLS

