/* SIT - The SIT Scene Kit
 *
 * Copyright 2016  Endless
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

#include "config.h"

#include "sittextnodeprivate.h"

#include "sitrendernodeprivate.h"
#include "sitrectprivate.h"
#include "sitrenderreplay.h"
#include "sitrenderprivate.h"

#include "sit/display/sitcairoprivate.h"
#include "sit/display/sitcolorprivate.h"

/**
 * SitTextNode:
 *
 * A render node drawing a set of glyphs.
 */
struct _SitTextNode
{
  SitRenderNode render_node;

  PangoFontMap *fontmap;
  PangoFont *font;
  gboolean has_color_glyphs;
  cairo_hint_style_t hint_style;

  SitColor color;
  graphene_point_t offset;

  guint num_glyphs;
  PangoGlyphInfo *glyphs;
};

static void
sit_text_node_finalize (SitRenderNode *node)
{
  SitTextNode *self = (SitTextNode *) node;
  SitRenderNodeClass *parent_class = g_type_class_peek (g_type_parent (SIT_TYPE_TEXT_NODE));

  g_object_unref (self->font);
  g_object_unref (self->fontmap);
  g_free (self->glyphs);
  sit_color_finish (&self->color);

  parent_class->finalize (node);
}

static void
sit_text_node_draw (SitRenderNode *node,
                    cairo_t       *cr,
                    SitCairoData  *data)
{
  SitTextNode *self = (SitTextNode *) node;
  PangoGlyphString glyphs;

  glyphs.num_glyphs = self->num_glyphs;
  glyphs.glyphs = self->glyphs;
  glyphs.log_clusters = NULL;

  cairo_save (cr);

  if (!sit_color_state_equal (data->ccs, SIT_COLOR_STATE_SRGB) &&
      self->has_color_glyphs)
    {
      g_warning ("whoopsie, color glyphs and we're not in sRGB");
    }
  else
    {
      sit_cairo_set_source_color (cr, data->ccs, &self->color);
      cairo_translate (cr, self->offset.x, self->offset.y);
      pango_cairo_show_glyph_string (cr, self->font, &glyphs);
    }

  cairo_restore (cr);
}

static void
sit_text_node_diff (SitRenderNode *node1,
                    SitRenderNode *node2,
                    SitDiffData   *data)
{
  SitTextNode *self1 = (SitTextNode *) node1;
  SitTextNode *self2 = (SitTextNode *) node2;

  if (self1->font == self2->font &&
      sit_color_equal (&self1->color, &self2->color) &&
      graphene_point_equal (&self1->offset, &self2->offset) &&
      self1->num_glyphs == self2->num_glyphs)
    {
      guint i;

      for (i = 0; i < self1->num_glyphs; i++)
        {
          PangoGlyphInfo *info1 = &self1->glyphs[i];
          PangoGlyphInfo *info2 = &self2->glyphs[i];

          if (info1->glyph == info2->glyph &&
              info1->geometry.width == info2->geometry.width &&
              info1->geometry.x_offset == info2->geometry.x_offset &&
              info1->geometry.y_offset == info2->geometry.y_offset &&
              info1->attr.is_cluster_start == info2->attr.is_cluster_start &&
              info1->attr.is_color == info2->attr.is_color)
            continue;

          sit_render_node_diff_impossible (node1, node2, data);
          return;
        }

      return;
    }

  sit_render_node_diff_impossible (node1, node2, data);
}

static SitRenderNode *
sit_text_node_replay (SitRenderNode   *node,
                      SitRenderReplay *replay)
{
  SitTextNode *self = (SitTextNode *) node;
  SitRenderNode *result;
  PangoFont *font;

  font = sit_render_replay_filter_font (replay, self->font);
  if (font == self->font)
    {
      g_object_unref (font);
      return sit_render_node_ref (node);
    }

  result = sit_text_node_new2 (font, 
                               &(PangoGlyphString) {
                                 self->num_glyphs,
                                 self->glyphs,
                                 NULL,
                               },
                               &self->color,
                               &self->offset);

  g_object_unref (font);

  return result;
}

static void
sit_text_node_class_init (gpointer g_class,
                          gpointer class_data)
{
  SitRenderNodeClass *node_class = g_class;

  node_class->node_type = SIT_TEXT_NODE;

  node_class->finalize = sit_text_node_finalize;
  node_class->draw = sit_text_node_draw;
  node_class->diff = sit_text_node_diff;
  node_class->replay = sit_text_node_replay;
}

SIT_DEFINE_RENDER_NODE_TYPE (SitTextNode, sit_text_node)

static inline float
pango_units_to_float (int i)
{
  return (float) i / PANGO_SCALE;
}

/**
 * sit_text_node_new:
 * @font: the `PangoFont` containing the glyphs
 * @glyphs: the `PangoGlyphString` to render
 * @color: the foreground color to render with
 * @offset: offset of the baseline
 *
 * Creates a render node that renders the given glyphs.
 *
 * Note that @color may not be used if the font contains
 * color glyphs.
 *
 * Returns: (nullable) (transfer full) (type SitTextNode): a new `SitRenderNode`
 */
SitRenderNode *
sit_text_node_new (PangoFont              *font,
                   PangoGlyphString       *glyphs,
                   const SitRGBA          *color,
                   const graphene_point_t *offset)
{
  SitColor color2;
  SitRenderNode *node;

  sit_color_init_from_rgba (&color2, color);
  node = sit_text_node_new2 (font, glyphs, &color2, offset);
  sit_color_finish (&color2);

  return node;
}

/*< private >
 * sit_text_node_new2:
 * @font: the `PangoFont` containing the glyphs
 * @glyphs: the `PangoGlyphString` to render
 * @color: the foreground color to render with
 * @offset: offset of the baseline
 *
 * Creates a render node that renders the given glyphs.
 *
 * Note that @color may not be used if the font contains
 * color glyphs.
 *
 * Returns: (nullable) (transfer full) (type SitTextNode): a new `SitRenderNode`
 */
SitRenderNode *
sit_text_node_new2 (PangoFont              *font,
                    PangoGlyphString       *glyphs,
                    const SitColor         *color,
                    const graphene_point_t *offset)
{
  SitTextNode *self;
  SitRenderNode *node;
  PangoRectangle ink_rect;
  PangoGlyphInfo *glyph_infos;
  int n;

  sit_get_glyph_string_extents (glyphs, font, &ink_rect);

  /* Don't create nodes with empty bounds */
  if (ink_rect.width == 0 || ink_rect.height == 0)
    return NULL;

  self = sit_render_node_alloc (SIT_TYPE_TEXT_NODE);
  node = (SitRenderNode *) self;
  node->preferred_depth = SIT_MEMORY_NONE;
  node->is_hdr = !sit_color_is_srgb (color);

  self->fontmap = g_object_ref (pango_font_get_font_map (font));
  self->font = g_object_ref (font);
  sit_color_init_copy (&self->color, color);
  self->offset = *offset;
  self->has_color_glyphs = FALSE;
  self->hint_style = sit_font_get_hint_style (font);

  glyph_infos = g_malloc_n (glyphs->num_glyphs, sizeof (PangoGlyphInfo));

  n = 0;
  for (int i = 0; i < glyphs->num_glyphs; i++)
    {
      /* skip empty glyphs */
      if (glyphs->glyphs[i].glyph == PANGO_GLYPH_EMPTY)
        continue;

      glyph_infos[n] = glyphs->glyphs[i];

      if (glyphs->glyphs[i].attr.is_color)
        self->has_color_glyphs = TRUE;

      n++;
    }

  node->needs_blending = n > 1;

  self->glyphs = glyph_infos;
  self->num_glyphs = n;

  sit_rect_init (&node->bounds,
                 offset->x + pango_units_to_float (ink_rect.x),
                 offset->y + pango_units_to_float (ink_rect.y),
                 pango_units_to_float (ink_rect.width),
                 pango_units_to_float (ink_rect.height));

  return node;
}


/**
 * sit_text_node_get_color:
 * @node: (type SitTextNode): a text `SitRenderNode`
 *
 * Retrieves the color used by the text @node.
 *
 * The value returned by this function will not be correct
 * if the render node was created for a non-sRGB color.
 *
 * Returns: (transfer none): the text color
 */
const SitRGBA *
sit_text_node_get_color (const SitRenderNode *node)
{
  const SitTextNode *self = (const SitTextNode *) node;

  /* NOTE: This is only correct for nodes with sRGB colors */
  return (const SitRGBA *) self->color.values;
}

/*< private >
 * sit_text_node_get_sit_color:
 * @node: (type SitTextNode): a `SitRenderNode`
 *
 * Retrieves the color of the given @node.
 *
 * Returns: (transfer none): the color of the node
 */
const SitColor *
sit_text_node_get_sit_color (const SitRenderNode *node)
{
  SitTextNode *self = (SitTextNode *) node;

  return &self->color;
}

/**
 * sit_text_node_get_font:
 * @node: (type SitTextNode): The `SitRenderNode`
 *
 * Returns the font used by the text @node.
 *
 * Returns: (transfer none): the font
 */
PangoFont *
sit_text_node_get_font (const SitRenderNode *node)
{
  const SitTextNode *self = (const SitTextNode *) node;

  return self->font;
}

cairo_hint_style_t
sit_text_node_get_font_hint_style (const SitRenderNode *node)
{
  const SitTextNode *self = (const SitTextNode *) node;

  return self->hint_style;
}

/**
 * sit_text_node_has_color_glyphs:
 * @node: (type SitTextNode): a text `SitRenderNode`
 *
 * Checks whether the text @node has color glyphs.
 *
 * Returns: %TRUE if the text node has color glyphs
 *
 * Since: 4.2
 */
gboolean
sit_text_node_has_color_glyphs (const SitRenderNode *node)
{
  const SitTextNode *self = (const SitTextNode *) node;

  return self->has_color_glyphs;
}

/**
 * sit_text_node_get_num_glyphs:
 * @node: (type SitTextNode): a text `SitRenderNode`
 *
 * Retrieves the number of glyphs in the text node.
 *
 * Returns: the number of glyphs
 */
guint
sit_text_node_get_num_glyphs (const SitRenderNode *node)
{
  const SitTextNode *self = (const SitTextNode *) node;

  return self->num_glyphs;
}

/**
 * sit_text_node_get_glyphs:
 * @node: (type SitTextNode): a text `SitRenderNode`
 * @n_glyphs: (out) (optional): the number of glyphs returned
 *
 * Retrieves the glyph information in the @node.
 *
 * Returns: (transfer none) (array length=n_glyphs): the glyph information
 */
const PangoGlyphInfo *
sit_text_node_get_glyphs (const SitRenderNode *node,
                          guint               *n_glyphs)
{
  const SitTextNode *self = (const SitTextNode *) node;

  if (n_glyphs != NULL)
    *n_glyphs = self->num_glyphs;

  return self->glyphs;
}

/**
 * sit_text_node_get_offset:
 * @node: (type SitTextNode): a text `SitRenderNode`
 *
 * Retrieves the offset applied to the text.
 *
 * Returns: (transfer none): a point with the horizontal and vertical offsets
 */
const graphene_point_t *
sit_text_node_get_offset (const SitRenderNode *node)
{
  const SitTextNode *self = (const SitTextNode *) node;

  return &self->offset;
}
