#pragma once

#include <glib.h>
#include <pango/pango.h>
#include <cairo.h>

G_BEGIN_DECLS

void       sit_render_ensure_resources  (void);

PangoFont *sit_reload_font (PangoFont            *font,
                            float                 scale,
                            cairo_hint_metrics_t  hint_metrics,
                            cairo_hint_style_t    hint_style,
                            cairo_antialias_t     antialias);

void       sit_get_glyph_string_extents (PangoGlyphString *glyphs,
                                         PangoFont        *font,
                                         PangoRectangle   *ink_rect);

cairo_hint_style_t sit_font_get_hint_style (PangoFont *font);

G_END_DECLS

