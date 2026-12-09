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

#include "sittexturenode.h"

#include "sitrendernodeprivate.h"
#include "sitrectprivate.h"
#include "sitrenderreplay.h"

#include "sit/display/sitcairoprivate.h"
#include "sit/display/sitcolorprivate.h"
#include "sit/display/sittextureprivate.h"
#include "sit/display/sittexturedownloaderprivate.h"

/* for oversized image fallback - we use a smaller size than Cairo
 * actually allows to avoid rounding errors in Cairo
 */
#define MAX_CAIRO_IMAGE_WIDTH 16384
#define MAX_CAIRO_IMAGE_HEIGHT 16384

/**
 * SitTextureNode:
 *
 * A render node for a `SitTexture`.
 */
struct _SitTextureNode
{
  SitRenderNode render_node;

  SitTexture *texture;
};

static void
sit_texture_node_finalize (SitRenderNode *node)
{
  SitTextureNode *self = (SitTextureNode *) node;
  SitRenderNodeClass *parent_class = g_type_class_peek (g_type_parent (SIT_TYPE_TEXTURE_NODE));

  g_clear_object (&self->texture);

  parent_class->finalize (node);
}

static void
sit_texture_node_draw_oversized (SitRenderNode *node,
                                 cairo_t       *cr,
                                 SitColorState *ccs)
{
  SitTextureNode *self = (SitTextureNode *) node;
  cairo_surface_t *surface;
  int x, y, width, height;
  SitTextureDownloader downloader;
  GBytes *bytes;
  const guchar *data;
  gsize stride;

  width = sit_texture_get_width (self->texture);
  height = sit_texture_get_height (self->texture);
  sit_texture_downloader_init (&downloader, self->texture);
  sit_texture_downloader_set_format (&downloader, SIT_MEMORY_DEFAULT);
  bytes = sit_texture_downloader_download_bytes (&downloader, &stride);
  sit_texture_downloader_finish (&downloader);
  data = g_bytes_get_data (bytes, NULL);
  sit_memory_convert_color_state ((guchar *) data,
                                  &SIT_MEMORY_LAYOUT_SIMPLE (
                                      SIT_MEMORY_DEFAULT,
                                      stride,
                                      width,
                                      height
                                  ),
                                  SIT_COLOR_STATE_SRGB,
                                  ccs);

  sit_cairo_rectangle_snap_to_grid (cr, &node->bounds);
  cairo_clip (cr);

  cairo_push_group (cr);
  cairo_set_operator (cr, CAIRO_OPERATOR_ADD);
  cairo_translate (cr,
                   node->bounds.origin.x,
                   node->bounds.origin.y);
  cairo_scale (cr, 
               node->bounds.size.width / width,
               node->bounds.size.height / height);

  for (x = 0; x < width; x += MAX_CAIRO_IMAGE_WIDTH)
    {
      int tile_width = MIN (MAX_CAIRO_IMAGE_WIDTH, width - x);
      for (y = 0; y < height; y += MAX_CAIRO_IMAGE_HEIGHT)
        {
          int tile_height = MIN (MAX_CAIRO_IMAGE_HEIGHT, height - y);
          surface = cairo_image_surface_create_for_data ((guchar *) data + stride * y + 4 * x,
                                                         CAIRO_FORMAT_ARGB32,
                                                         tile_width, tile_height,
                                                         stride);

          cairo_set_source_surface (cr, surface, x, y);
          cairo_pattern_set_extend (cairo_get_source (cr), CAIRO_EXTEND_PAD);
          cairo_rectangle (cr, x, y, tile_width, tile_height);
          cairo_fill (cr);

          cairo_surface_finish (surface);
          cairo_surface_destroy (surface);
        }
    }

  cairo_pop_group_to_source (cr);
  cairo_paint (cr);
}

static void
sit_texture_node_draw (SitRenderNode *node,
                       cairo_t       *cr,
                       SitCairoData  *data)
{
  SitTextureNode *self = (SitTextureNode *) node;
  cairo_surface_t *surface;
  cairo_pattern_t *pattern;
  cairo_matrix_t matrix;
  int width, height;

  width = sit_texture_get_width (self->texture);
  height = sit_texture_get_height (self->texture);
  if (width > MAX_CAIRO_IMAGE_WIDTH || height > MAX_CAIRO_IMAGE_HEIGHT)
    {
      sit_texture_node_draw_oversized (node, cr, data->ccs);
      return;
    }

  surface = sit_texture_download_surface (self->texture, data->ccs);
  pattern = cairo_pattern_create_for_surface (surface);
  cairo_pattern_set_extend (pattern, CAIRO_EXTEND_PAD);

  cairo_matrix_init_scale (&matrix,
                           width / node->bounds.size.width,
                           height / node->bounds.size.height);
  cairo_matrix_translate (&matrix,
                          -node->bounds.origin.x,
                          -node->bounds.origin.y);
  cairo_pattern_set_matrix (pattern, &matrix);

  cairo_set_source (cr, pattern);
  cairo_pattern_destroy (pattern);
  cairo_surface_destroy (surface);

  sit_cairo_rect (cr, &node->bounds);
  cairo_fill (cr);
}

static void
sit_texture_node_diff (SitRenderNode *node1,
                       SitRenderNode *node2,
                       SitDiffData   *data)
{
  SitTextureNode *self1 = (SitTextureNode *) node1;
  SitTextureNode *self2 = (SitTextureNode *) node2;
  cairo_region_t *sub;

  if (!sit_rect_equal (&node1->bounds, &node2->bounds) ||
      sit_texture_get_width (self1->texture) != sit_texture_get_width (self2->texture) ||
      sit_texture_get_height (self1->texture) != sit_texture_get_height (self2->texture))
    {
      sit_render_node_diff_impossible (node1, node2, data);
      return;
    }

  if (self1->texture == self2->texture)
    return;

  sub = cairo_region_create ();
  sit_texture_diff (self1->texture, self2->texture, sub);
  sit_cairo_region_union_affine (data->region,
                                 sub,
                                 node1->bounds.size.width / sit_texture_get_width (self1->texture),
                                 node1->bounds.size.height / sit_texture_get_height (self1->texture),
                                 node1->bounds.origin.x,
                                 node1->bounds.origin.y);
  cairo_region_destroy (sub);
}

static SitRenderNode *
sit_texture_node_replay (SitRenderNode   *node,
                         SitRenderReplay *replay)
{
  SitTextureNode *self = (SitTextureNode *) node;
  SitTexture *texture;
  SitRenderNode *result;

  texture = sit_render_replay_filter_texture (replay, self->texture);
  if (self->texture == texture)
    {
      g_object_unref (texture);
      return sit_render_node_ref (node);
    }

  result = sit_texture_node_new (texture, &node->bounds);
  g_object_unref (texture);

  return result;
}

static void
sit_texture_node_class_init (gpointer g_class,
                             gpointer class_data)
{
  SitRenderNodeClass *node_class = g_class;

  node_class->node_type = SIT_TEXTURE_NODE;

  node_class->finalize = sit_texture_node_finalize;
  node_class->draw = sit_texture_node_draw;
  node_class->diff = sit_texture_node_diff;
  node_class->replay = sit_texture_node_replay;
}

SIT_DEFINE_RENDER_NODE_TYPE (SitTextureNode, sit_texture_node)

/**
 * sit_texture_node_get_texture:
 * @node: (type SitTextureNode): a `SitRenderNode` of type %SIT_TEXTURE_NODE
 *
 * Retrieves the `SitTexture` used when creating this `SitRenderNode`.
 *
 * Returns: (transfer none): the `SitTexture`
 */
SitTexture *
sit_texture_node_get_texture (const SitRenderNode *node)
{
  const SitTextureNode *self = (const SitTextureNode *) node;

  return self->texture;
}

/**
 * sit_texture_node_new:
 * @texture: the `SitTexture`
 * @bounds: the rectangle to render the texture into
 *
 * Creates a `SitRenderNode` that will render the given
 * @texture into the area given by @bounds.
 *
 * Note that SIT applies linear filtering when textures are
 * scaled and transformed. See [class@Sit.TextureScaleNode]
 * for a way to influence filtering.
 *
 * Returns: (transfer full) (type SitTextureNode): A new `SitRenderNode`
 */
SitRenderNode *
sit_texture_node_new (SitTexture            *texture,
                      const graphene_rect_t *bounds)
{
  SitTextureNode *self;
  SitRenderNode *node;

  g_return_val_if_fail (SIT_IS_TEXTURE (texture), NULL);
  g_return_val_if_fail (bounds != NULL, NULL);

  self = sit_render_node_alloc (SIT_TYPE_TEXTURE_NODE);
  node = (SitRenderNode *) self;
  node->fully_opaque = sit_memory_format_alpha (sit_texture_get_format (texture)) == SIT_MEMORY_ALPHA_OPAQUE;
  node->is_hdr = sit_color_state_is_hdr (sit_texture_get_color_state (texture));

  self->texture = g_object_ref (texture);
  sit_rect_init_from_rect (&node->bounds, bounds);
  sit_rect_normalize (&node->bounds);

  node->preferred_depth = sit_texture_get_depth (texture);

  return node;
}
