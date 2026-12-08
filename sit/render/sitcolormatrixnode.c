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

#include "sitcolormatrixnodeprivate.h"

#include "sitrectprivate.h"
#include "sitrenderreplay.h"

#include "sitrendernodeprivate.h"

#include "sit/display/sitcairoprivate.h"

/**
 * SitColorMatrixNode:
 *
 * A render node controlling the color matrix of its single child node.
 */
struct _SitColorMatrixNode
{
  SitRenderNode render_node;

  SitRenderNode *child;
  SitColorState *color_state;
  graphene_matrix_t color_matrix;
  graphene_vec4_t color_offset;
};

static void
sit_color_matrix_node_finalize (SitRenderNode *node)
{
  SitColorMatrixNode *self = (SitColorMatrixNode *) node;
  SitRenderNodeClass *parent_class = g_type_class_peek (g_type_parent (SIT_TYPE_COLOR_MATRIX_NODE));

  sit_render_node_unref (self->child);

  parent_class->finalize (node);
}

void
apply_color_matrix_to_pattern (cairo_pattern_t         *pattern,
                               const graphene_matrix_t *color_matrix,
                               const graphene_vec4_t   *color_offset,
                               SitColorState           *color_state,
                               SitCairoData            *cairo_data)
{
  cairo_surface_t *surface, *image_surface;
  guchar *data;
  gsize x, y, width, height, stride;
  float alpha;
  graphene_vec4_t pixel;
  guint32 *pixel_data;
  gboolean cs_equal;
  SitColor c, l;

  cairo_pattern_get_surface (pattern, &surface);
  image_surface = cairo_surface_map_to_image (surface, NULL);

  data = cairo_image_surface_get_data (image_surface);
  width = cairo_image_surface_get_width (image_surface);
  height = cairo_image_surface_get_height (image_surface);
  stride = cairo_image_surface_get_stride (image_surface);

  cs_equal = sit_color_state_equal (cairo_data->ccs, color_state);

  for (y = 0; y < height; y++)
    {
      pixel_data = (guint32 *) data;
      for (x = 0; x < width; x++)
        {
          alpha = ((pixel_data[x] >> 24) & 0xFF) / 255.0;

          if (alpha == 0)
            {
              graphene_vec4_init (&pixel, 0.0, 0.0, 0.0, 0.0);
            }
          else
            {
              float r, g, b;

              r = ((pixel_data[x] >> 16) & 0xFF) / (255.0 * alpha);
              g = ((pixel_data[x] >>  8) & 0xFF) / (255.0 * alpha);
              b = ( pixel_data[x]        & 0xFF) / (255.0 * alpha);

              if (!cs_equal)
                {
                  sit_color_init (&c, cairo_data->ccs, (float[]) { r, g, b, alpha });
                  sit_color_convert (&l, color_state, &c);

                  r = l.r;
                  g = l.g;
                  b = l.b;
                  alpha = l.a;
                }

              graphene_vec4_init (&pixel, r, g, b, alpha);

              graphene_matrix_transform_vec4 (color_matrix, &pixel, &pixel);
            }

          graphene_vec4_add (&pixel, color_offset, &pixel);

          if (!cs_equal)
            {
              float v[4];

              graphene_vec4_to_float (&pixel, v);
              sit_color_init (&l, color_state, v);
              sit_color_convert (&c, cairo_data->ccs, &l);
              graphene_vec4_init_from_float (&pixel, c.values);
            }

          alpha = graphene_vec4_get_w (&pixel);

          if (alpha > 0.0)
            {
              alpha = MIN (alpha, 1.0);
              pixel_data[x] = (((guint32) roundf (alpha * 255)) << 24) |
                              (((guint32) roundf (CLAMP (graphene_vec4_get_x (&pixel), 0, 1) * alpha * 255)) << 16) |
                              (((guint32) roundf (CLAMP (graphene_vec4_get_y (&pixel), 0, 1) * alpha * 255)) <<  8) |
                               ((guint32) roundf (CLAMP (graphene_vec4_get_z (&pixel), 0, 1) * alpha * 255));
            }
          else
            {
              pixel_data[x] = 0;
            }
        }
      data += stride;
    }

  cairo_surface_mark_dirty (image_surface);
  cairo_surface_unmap_image (surface, image_surface);
  /* https://gitlab.freedesktop.org/cairo/cairo/-/merge_requests/487 */
  cairo_surface_mark_dirty (surface);
}

static void
sit_color_matrix_node_draw (SitRenderNode *node,
                            cairo_t       *cr,
                            SitCairoData  *data)
{
  SitColorMatrixNode *self = (SitColorMatrixNode *) node;
  cairo_pattern_t *pattern;

  /* clip so the push_group() creates a smaller surface */
  sit_cairo_rect (cr, &node->bounds);
  cairo_clip (cr);

  if (sit_cairo_is_all_clipped (cr))
    return;

  cairo_push_group (cr);

  sit_render_node_draw_full (self->child, cr, data);

  pattern = cairo_pop_group (cr);
  apply_color_matrix_to_pattern (pattern, &self->color_matrix, &self->color_offset, self->color_state, data);

  cairo_set_source (cr, pattern);
  cairo_paint (cr);

  cairo_pattern_destroy (pattern);
}

static void
sit_color_matrix_node_diff (SitRenderNode *node1,
                            SitRenderNode *node2,
                            SitDiffData   *data)
{
  SitColorMatrixNode *self1 = (SitColorMatrixNode *) node1;
  SitColorMatrixNode *self2 = (SitColorMatrixNode *) node2;

  if (sit_color_state_equal (self1->color_state, self2->color_state) &&
      graphene_vec4_equal (&self1->color_offset, &self2->color_offset) &&
      graphene_matrix_equal_fast (&self1->color_matrix, &self2->color_matrix))
    {
      sit_render_node_diff (self1->child, self2->child, data);
      return;
    }

  sit_render_node_diff_impossible (node1, node2, data);
}

static SitRenderNode **
sit_color_matrix_node_get_children (SitRenderNode *node,
                                    gsize         *n_children)
{
  SitColorMatrixNode *self = (SitColorMatrixNode *) node;

  *n_children = 1;

  return &self->child;
}

static SitRenderNode *
sit_color_matrix_node_replay (SitRenderNode   *node,
                              SitRenderReplay *replay)
{
  SitColorMatrixNode *self = (SitColorMatrixNode *) node;
  SitRenderNode *result, *child;

  child = sit_render_replay_filter_node (replay, self->child);

  if (child == NULL)
    return NULL;

  if (child == self->child)
    result = sit_render_node_ref (node);
  else
    result = sit_color_matrix_node_new2 (child,
                                         self->color_state,
                                         &self->color_matrix,
                                         &self->color_offset);

  sit_render_node_unref (child);

  return result;
}

static void
sit_color_matrix_node_class_init (gpointer g_class,
                                  gpointer class_data)
{
  SitRenderNodeClass *node_class = g_class;

  node_class->node_type = SIT_COLOR_MATRIX_NODE;

  node_class->finalize = sit_color_matrix_node_finalize;
  node_class->draw = sit_color_matrix_node_draw;
  node_class->diff = sit_color_matrix_node_diff;
  node_class->get_children = sit_color_matrix_node_get_children;
  node_class->replay = sit_color_matrix_node_replay;
}

SIT_DEFINE_RENDER_NODE_TYPE (SitColorMatrixNode, sit_color_matrix_node)

/**
 * sit_color_matrix_node_new:
 * @child: The node to draw
 * @color_matrix: The matrix to apply
 * @color_offset: Values to add to the color
 *
 * Creates a `SitRenderNode` that will drawn the @child with
 * @color_matrix.
 *
 * In particular, the node will transform colors by applying
 *
 *     pixel = transpose(color_matrix) * pixel + color_offset
 *
 * for every pixel. The transformation operates on unpremultiplied
 * colors, with color components ordered R, G, B, A.
 *
 * Returns: (transfer full) (type SitColorMatrixNode): A new `SitRenderNode`
 */
SitRenderNode *
sit_color_matrix_node_new (SitRenderNode           *child,
                           const graphene_matrix_t *color_matrix,
                           const graphene_vec4_t   *color_offset)
{
  return sit_color_matrix_node_new2 (child, SIT_COLOR_STATE_SRGB,
                                     color_matrix, color_offset);
}

/*< private >
 * sit_color_matrix_node_new2:
 * @child: The node to draw
 * @color_state: the color state to operate in
 * @color_matrix: The matrix to apply
 * @color_offset: Values to add to the color
 *
 * Creates a `SitRenderNode` that will drawn the @child with
 * @color_matrix.
 *
 * In particular, the node will transform colors by applying
 *
 *     pixel = transpose(color_matrix) * pixel + color_offset
 *
 * for every pixel. The transformation operates on unpremultiplied
 * colors, with color components ordered R, G, B, A.
 *
 * Returns: (transfer full) (type SitColorMatrixNode): A new `SitRenderNode`
 */
SitRenderNode *
sit_color_matrix_node_new2 (SitRenderNode           *child,
                            SitColorState           *color_state,
                            const graphene_matrix_t *color_matrix,
                            const graphene_vec4_t   *color_offset)
{
  SitColorMatrixNode *self;
  SitRenderNode *node;

  g_return_val_if_fail (SIT_IS_RENDER_NODE (child), NULL);
  g_return_val_if_fail (SIT_IS_DEFAULT_COLOR_STATE (color_state), NULL);

  self = sit_render_node_alloc (SIT_TYPE_COLOR_MATRIX_NODE);
  node = (SitRenderNode *) self;

  self->child = sit_render_node_ref (child);
  self->color_state = sit_color_state_ref (color_state);
  graphene_matrix_init_from_matrix (&self->color_matrix, color_matrix);
  graphene_vec4_init_from_vec4 (&self->color_offset, color_offset);

  sit_rect_init_from_rect (&node->bounds, &child->bounds);

  node->preferred_depth = sit_render_node_get_preferred_depth (child);
  node->is_hdr = sit_render_node_is_hdr (child);
  node->contains_subsurface_node = sit_render_node_contains_subsurface_node (child);
  node->contains_paste_node = sit_render_node_contains_paste_node (child);

  return node;
}

/**
 * sit_color_matrix_node_get_child:
 * @node: (type SitColorMatrixNode): a color matrix `SitRenderNode`
 *
 * Gets the child node that is getting its colors modified by the given @node.
 *
 * Returns: (transfer none): The child that is getting its colors modified
 **/
SitRenderNode *
sit_color_matrix_node_get_child (const SitRenderNode *node)
{
  const SitColorMatrixNode *self = (const SitColorMatrixNode *) node;

  return self->child;
}

/**
 * sit_color_matrix_node_get_color_matrix:
 * @node: (type SitColorMatrixNode): a color matrix `SitRenderNode`
 *
 * Retrieves the color matrix used by the @node.
 *
 * Returns: a 4x4 color matrix
 */
const graphene_matrix_t *
sit_color_matrix_node_get_color_matrix (const SitRenderNode *node)
{
  const SitColorMatrixNode *self = (const SitColorMatrixNode *) node;

  return &self->color_matrix;
}

/**
 * sit_color_matrix_node_get_color_offset:
 * @node: (type SitColorMatrixNode): a color matrix `SitRenderNode`
 *
 * Retrieves the color offset used by the @node.
 *
 * Returns: a color vector
 */
const graphene_vec4_t *
sit_color_matrix_node_get_color_offset (const SitRenderNode *node)
{
  const SitColorMatrixNode *self = (const SitColorMatrixNode *) node;

  return &self->color_offset;
}

/*< private >
 * sit_color_matrix_node_get_color_state:
 * @node: (type SitColorMatrixNode): a `SitRenderNode`
 *
 * Retrieves the color state of the @node.
 *
 * Returns: (transfer none): the color state
 */
SitColorState *
sit_color_matrix_node_get_color_state (const SitRenderNode *node)
{
  const SitColorMatrixNode *self = (const SitColorMatrixNode *) node;

  return self->color_state;
}
