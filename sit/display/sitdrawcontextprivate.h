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

#include "sitdrawcontext.h"

#include "sitcolorstateprivate.h"
#include "sitmemoryformatprivate.h"

#include <graphene.h>

G_BEGIN_DECLS

#define SIT_DRAW_CONTEXT_CLASS(klass) 	(G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_DRAW_CONTEXT, SitDrawContextClass))
#define SIT_IS_DRAW_CONTEXT_CLASS(klass)	(G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_DRAW_CONTEXT))
#define SIT_DRAW_CONTEXT_GET_CLASS(obj)	(G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_DRAW_CONTEXT, SitDrawContextClass))

typedef struct _SitDrawContextClass SitDrawContextClass;

struct _SitDrawContext
{
  GObject parent_instance;
};

struct _SitDrawContextClass
{
  GObjectClass parent_class;

  void                  (* begin_frame)                         (SitDrawContext         *context,
                                                                 gpointer                context_data,
                                                                 SitMemoryDepth          depth,
                                                                 cairo_region_t         *update_area,
                                                                 SitColorState         **out_color_state,
                                                                 SitMemoryDepth         *out_depth);
  void                  (* end_frame)                           (SitDrawContext         *context,
                                                                 gpointer                context_data,
                                                                 cairo_region_t         *painted);
  void                  (* empty_frame)                         (SitDrawContext         *context);
  void                  (* surface_resized)                     (SitDrawContext         *context);
  gboolean              (* surface_attach)                      (SitDrawContext         *context,
                                                                 GError                **error);
  void                  (* surface_detach)                      (SitDrawContext         *context);
};

void                    sit_draw_context_surface_resized        (SitDrawContext         *context);

void                    sit_draw_context_begin_frame_full       (SitDrawContext         *context,
                                                                 gpointer                context_data,
                                                                 SitMemoryDepth          depth,
                                                                 const cairo_region_t   *region,
                                                                 const graphene_rect_t  *opaque);
void                    sit_draw_context_end_frame_full         (SitDrawContext         *context,
                                                                 gpointer                context_data);

void                    sit_draw_context_empty_frame            (SitDrawContext         *context);

gboolean                sit_draw_context_attach                 (SitDrawContext         *self,
                                                                 GError                **error);
void                    sit_draw_context_detach                 (SitDrawContext         *self);

const cairo_region_t *  sit_draw_context_get_render_region      (SitDrawContext         *self);
SitColorState *         sit_draw_context_get_color_state        (SitDrawContext         *self);
SitMemoryDepth          sit_draw_context_get_depth              (SitDrawContext         *self);
void                    sit_draw_context_get_buffer_size        (SitDrawContext         *self,
                                                                 guint                  *out_width,
                                                                 guint                  *out_height);


G_END_DECLS

