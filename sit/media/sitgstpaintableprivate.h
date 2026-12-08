/*
 * Copyright © 2018 Benjamin Otte
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Authors: Benjamin Otte <otte@gnome.org>
 */

#pragma once

#include <sit/display.h>
#include <graphene.h>

G_BEGIN_DECLS

#define SIT_TYPE_GST_PAINTABLE (sit_gst_paintable_get_type ())

G_DECLARE_FINAL_TYPE (SitGstPaintable, sit_gst_paintable, SIT, GST_PAINTABLE, GObject)

SitPaintable *  sit_gst_paintable_new                   (void);

void            sit_gst_paintable_realize               (SitGstPaintable        *self,
                                                         SitSurface             *surface);
void            sit_gst_paintable_unrealize             (SitGstPaintable        *self,
                                                         SitSurface             *surface);
void            sit_gst_paintable_queue_set_texture     (SitGstPaintable        *self,
                                                         SitTexture             *texture,
                                                         double                  pixel_aspect_ratio,
                                                         const graphene_rect_t  *viewport,
                                                         int                     orientation);

G_END_DECLS
