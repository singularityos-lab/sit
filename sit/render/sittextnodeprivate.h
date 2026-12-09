#pragma once

#include "sittextnode.h"
#include "sit/display/sitcolorprivate.h"

G_BEGIN_DECLS

void            sit_text_node_serialize_glyphs          (SitRenderNode               *self,
                                                         GString                     *str);
 
cairo_hint_style_t
                sit_text_node_get_font_hint_style       (const SitRenderNode         *self) G_GNUC_PURE;

SitRenderNode * sit_text_node_new2                      (PangoFont              *font,
                                                         PangoGlyphString       *glyphs,
                                                         const SitColor         *color,
                                                         const graphene_point_t *offset);
const SitColor *sit_text_node_get_sit_color             (const SitRenderNode    *node);

G_END_DECLS
