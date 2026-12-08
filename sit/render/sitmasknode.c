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

#include "sitmasknode.h"

#include "sitrendernodeprivate.h"
#include "sitrenderreplay.h"

#include "sitcolormatrixnodeprivate.h"
#include "sitrectprivate.h"
#include "sit/display/sitcairoprivate.h"

/**
 * SitMaskNode:
 *
 * A render node masking one child node with another.
 *
 * Since: 4.10
 */
typedef struct _SitMaskNode SitMaskNode;

struct _SitMaskNode
{
  SitRenderNode render_node;

  union {
    SitRenderNode *children[2];
    struct {
      SitRenderNode *source;
      SitRenderNode *mask;
    };
  };
  SitMaskMode mask_mode;
};

static void
sit_mask_node_finalize (SitRenderNode *node)
{
  SitMaskNode *self = (SitMaskNode *) node;
  SitRenderNodeClass *parent_class = g_type_class_peek (g_type_parent (SIT_TYPE_MASK_NODE));

  sit_render_node_unref (self->source);
  sit_render_node_unref (self->mask);

  parent_class->finalize (node);
}

static void
apply_luminance_to_pattern (cairo_pattern_t *pattern,
                            gboolean         invert_luminance)
{
  cairo_surface_t *surface, *image_surface;
  guchar *data;
  gsize x, y, width, height, stride;
  guint red, green, blue, alpha, luminance;
  guint32* pixel_data;

  cairo_pattern_get_surface (pattern, &surface);
  image_surface = cairo_surface_map_to_image (surface, NULL);

  data = cairo_image_surface_get_data (image_surface);
  width = cairo_image_surface_get_width (image_surface);
  height = cairo_image_surface_get_height (image_surface);
  stride = cairo_image_surface_get_stride (image_surface);

  for (y = 0; y < height; y++)
    {
      pixel_data = (guint32 *) data;
      for (x = 0; x < width; x++)
        {
          alpha = (pixel_data[x] >> 24) & 0xFF;
          red   = (pixel_data[x] >> 16) & 0xFF;
          green = (pixel_data[x] >>  8) & 0xFF;
          blue  = (pixel_data[x] >>  0) & 0xFF;

          luminance = 2126 * red + 7152 * green + 722 * blue;
          if (invert_luminance)
            luminance = 10000 * alpha - luminance;
          luminance = (luminance + 5000) / 10000;

          pixel_data[x] = luminance * 0x1010101;
        }
      data += stride;
    }

  cairo_surface_mark_dirty (image_surface);
  cairo_surface_unmap_image (surface, image_surface);
  /* https://gitlab.freedesktop.org/cairo/cairo/-/merge_requests/487 */
  cairo_surface_mark_dirty (surface);
}

static void
sit_mask_node_draw (SitRenderNode *node,
                    cairo_t       *cr,
                    SitCairoData  *data)
{
  SitMaskNode *self = (SitMaskNode *) node;
  cairo_pattern_t *mask_pattern;
  graphene_matrix_t color_matrix;
  graphene_vec4_t color_offset;

  /* clip so the push_group() creates a smaller surface */
  sit_cairo_rectangle_snap_to_grid (cr, &node->bounds);
  cairo_clip (cr);

  if (sit_cairo_is_all_clipped (cr))
    return;

  cairo_push_group (cr);
  sit_render_node_draw_full (self->source, cr, data);
  cairo_pop_group_to_source (cr);

  cairo_push_group (cr);
  sit_render_node_draw_full (self->mask, cr, data);
  mask_pattern = cairo_pop_group (cr);

  switch (self->mask_mode)
    {
    case SIT_MASK_MODE_ALPHA:
      break;
    case SIT_MASK_MODE_INVERTED_ALPHA:
      graphene_matrix_init_from_float (&color_matrix, (float[]){  0,  0,  0,  0,
                                                                  0,  0,  0,  0,
                                                                  0,  0,  0,  0,
                                                                 -1, -1, -1, -1 });
      graphene_vec4_init (&color_offset, 1, 1, 1, 1);
      apply_color_matrix_to_pattern (mask_pattern, &color_matrix, &color_offset, data->ccs, data);
      break;
    case SIT_MASK_MODE_LUMINANCE:
      apply_luminance_to_pattern (mask_pattern, FALSE);
      break;
    case SIT_MASK_MODE_INVERTED_LUMINANCE:
      apply_luminance_to_pattern (mask_pattern, TRUE);
      break;
    default:
      g_assert_not_reached ();
    }

  cairo_mask (cr, mask_pattern);

  cairo_pattern_destroy (mask_pattern);
}

static void
sit_mask_node_diff (SitRenderNode *node1,
                    SitRenderNode *node2,
                    SitDiffData   *data)
{
  SitMaskNode *self1 = (SitMaskNode *) node1;
  SitMaskNode *self2 = (SitMaskNode *) node2;

  if (self1->mask_mode != self2->mask_mode)
    {
      sit_render_node_diff_impossible (node1, node2, data);
      return;
    }

  sit_render_node_diff (self1->source, self2->source, data);
  sit_render_node_diff (self1->mask, self2->mask, data);
}

static SitRenderNode **
sit_mask_node_get_children (SitRenderNode *node,
                            gsize         *n_children)
{
  SitMaskNode *self = (SitMaskNode *) node;

  *n_children = G_N_ELEMENTS (self->children);

  return self->children;
}

static SitRenderNode *
sit_mask_node_replay (SitRenderNode   *node,
                      SitRenderReplay *replay)
{
  SitMaskNode *self = (SitMaskNode *) node;
  SitRenderNode *result, *source, *mask;

  source = sit_render_replay_filter_node (replay, self->source);
  mask = sit_render_replay_filter_node (replay, self->mask);

  if (source == NULL)
    {
      g_clear_pointer (&mask, sit_render_node_unref);
      return NULL;
    }

  if (mask == NULL)
    {
      if (self->mask_mode == SIT_MASK_MODE_INVERTED_ALPHA)
        result = sit_render_node_ref (source);
      else
        result = NULL;
    }
  else if (source == self->source && mask == self->mask)
    {
      result = sit_render_node_ref (node);
    }
  else
    {
      result = sit_mask_node_new (source, mask, self->mask_mode);
    }

  g_clear_pointer (&source, sit_render_node_unref);
  g_clear_pointer (&mask, sit_render_node_unref);

  return result;
}

static void
sit_mask_node_class_init (gpointer g_class,
                          gpointer class_data)
{
  SitRenderNodeClass *node_class = g_class;

  node_class->node_type = SIT_MASK_NODE;

  node_class->finalize = sit_mask_node_finalize;
  node_class->draw = sit_mask_node_draw;
  node_class->diff = sit_mask_node_diff;
  node_class->get_children = sit_mask_node_get_children;
  node_class->replay = sit_mask_node_replay;
}

SIT_DEFINE_RENDER_NODE_TYPE (SitMaskNode, sit_mask_node)

/**
 * sit_mask_node_new:
 * @source: The source node to be drawn
 * @mask: The node to be used as mask
 * @mask_mode: The mask mode to use
 *
 * Creates a `SitRenderNode` that will mask a given node by another.
 *
 * The @mask_mode determines how the 'mask values' are derived from
 * the colors of the @mask. Applying the mask consists of multiplying
 * the 'mask value' with the alpha of the source.
 *
 * Returns: (transfer full) (type SitMaskNode): A new `SitRenderNode`
 *
 * Since: 4.10
 */
SitRenderNode *
sit_mask_node_new (SitRenderNode *source,
                   SitRenderNode *mask,
                   SitMaskMode    mask_mode)
{
  SitMaskNode *self;
  SitRenderNode *node;

  g_return_val_if_fail (SIT_IS_RENDER_NODE (source), NULL);
  g_return_val_if_fail (SIT_IS_RENDER_NODE (mask), NULL);

  self = sit_render_node_alloc (SIT_TYPE_MASK_NODE);
  node = (SitRenderNode *) self;
  self->source = sit_render_node_ref (source);
  self->mask = sit_render_node_ref (mask);
  self->mask_mode = mask_mode;

  if (mask_mode == SIT_MASK_MODE_INVERTED_ALPHA)
    node->bounds = source->bounds;
  else if (!sit_rect_intersection (&source->bounds, &mask->bounds, &node->bounds))
    node->bounds = *graphene_rect_zero ();

  node->preferred_depth = sit_render_node_get_preferred_depth (source);
  node->is_hdr = sit_render_node_is_hdr (source) ||
                 sit_render_node_is_hdr (mask);
  node->contains_subsurface_node = sit_render_node_contains_subsurface_node (source) ||
                                   sit_render_node_contains_subsurface_node (mask);
  node->contains_paste_node = sit_render_node_contains_paste_node (source) ||
                              sit_render_node_contains_paste_node (mask);

  return node;
}

/**
 * sit_mask_node_get_source:
 * @node: (type SitMaskNode): a mask `SitRenderNode`
 *
 * Retrieves the source `SitRenderNode` child of the @node.
 *
 * Returns: (transfer none): the source child node
 *
 * Since: 4.10
 */
SitRenderNode *
sit_mask_node_get_source (const SitRenderNode *node)
{
  const SitMaskNode *self = (const SitMaskNode *) node;

  g_return_val_if_fail (SIT_IS_RENDER_NODE_TYPE (node, SIT_MASK_NODE), NULL);

  return self->source;
}

/**
 * sit_mask_node_get_mask:
 * @node: (type SitMaskNode): a mask `SitRenderNode`
 *
 * Retrieves the mask `SitRenderNode` child of the @node.
 *
 * Returns: (transfer none): the mask child node
 *
 * Since: 4.10
 */
SitRenderNode *
sit_mask_node_get_mask (const SitRenderNode *node)
{
  const SitMaskNode *self = (const SitMaskNode *) node;

  g_return_val_if_fail (SIT_IS_RENDER_NODE_TYPE (node, SIT_MASK_NODE), NULL);

  return self->mask;
}

/**
 * sit_mask_node_get_mask_mode:
 * @node: (type SitMaskNode): a blending `SitRenderNode`
 *
 * Retrieves the mask mode used by @node.
 *
 * Returns: the mask mode
 *
 * Since: 4.10
 */
SitMaskMode
sit_mask_node_get_mask_mode (const SitRenderNode *node)
{
  const SitMaskNode *self = (const SitMaskNode *) node;

  return self->mask_mode;
}
