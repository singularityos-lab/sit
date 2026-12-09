/* SIT - The SIT Scene Kit
 *
 * Copyright 2017 Red Hat, Inc.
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

#include <pango/pango.h>
#include "sit/render/sitrendersnapshot.h"
#include "sit/display/sitcolorprivate.h"

G_BEGIN_DECLS

#define SIT_TYPE_PANGO_RENDERER            (sit_pango_renderer_get_type ())
#define SIT_PANGO_RENDERER(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_PANGO_RENDERER, SitPangoRenderer))
#define SIT_IS_PANGO_RENDERER(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_PANGO_RENDERER))
#define SIT_PANGO_RENDERER_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_PANGO_RENDERER, SitPangoRendererClass))
#define SIT_IS_PANGO_RENDERER_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_PANGO_RENDERER))
#define SIT_PANGO_RENDERER_GET_CLASS(obj)  (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_PANGO_RENDERER, SitPangoRendererClass))

typedef struct _SitPangoRenderer      SitPangoRenderer;
typedef struct _SitPangoRendererClass SitPangoRendererClass;

typedef gboolean (*SitPangoShapeHandler) (PangoAttrShape         *attr,
                                          SitSnapshotBase            *snapshot,
                                          double                  width,
                                          double                  height);

/*
 * This is a PangoRenderer implementation that translates all the draw calls to
 * sit render nodes, using the SitSnapshot helper class. Glyphs are translated
 * to text nodes, other draw calls may fall back to cairo nodes.
 */

struct _SitPangoRenderer
{
  PangoRenderer          parent_instance;

  SitSnapshot           *snapshot;
  SitColor               fg_color;

  gboolean               has_shadow;
  graphene_point_t       shadow_offset;
  SitColor               shadow_color;
  double                 shadow_radius;

  guint                  is_cached_renderer : 1;

  SitPangoShapeHandler   shape_handler;
};

struct _SitPangoRendererClass
{
  PangoRendererClass parent_class;
};

GType             sit_pango_renderer_get_type  (void) G_GNUC_CONST;

G_DEFINE_AUTOPTR_CLEANUP_FUNC (SitPangoRenderer, g_object_unref)

void              sit_pango_renderer_set_shape_handler (SitPangoRenderer      *crenderer,
                                                        SitPangoShapeHandler handler);
SitPangoRenderer *sit_pango_renderer_acquire   (void);
void              sit_pango_renderer_release   (SitPangoRenderer      *crenderer);
void              sit_pango_renderer_reset     (SitPangoRenderer      *crenderer);
void              sit_pango_renderer_finish    (SitPangoRenderer      *crenderer);
void              sit_pango_renderer_set_shadow (SitPangoRenderer       *crenderer,
                                                 const graphene_point_t *offset,
                                                 const SitColor         *color,
                                                 double                  radius);
void              sit_pango_renderer_clear_shadow (SitPangoRenderer   *crenderer);

gboolean          sit_pango_glyph_item_has_color_glyphs (PangoGlyphItem *item);
gboolean          sit_pango_layout_has_color_glyphs     (PangoLayout    *layout);

G_END_DECLS

