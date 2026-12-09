/* SIT - The SIT Scene Kit
 *
 * Copyright 2025  Benjamin Otte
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

#include "sitdisplacementnodeprivate.h"

#include "sitcontainernodeprivate.h"
#include "sitrectprivate.h"
#include "sitrendernodeprivate.h"
#include "sitrenderreplay.h"

#include "sit/display/sitcairoprivate.h"

#if 0
#define DEBUG g_print
#else
#define DEBUG(...)
#endif

/*< private >
 * SitDisplacementNode:
 *
 * A render node that uses a displacement map to offset each pixel of the
 * child.
 *
 * Since: 4.22
 */
struct _SitDisplacementNode
{
  SitRenderNode render_node;

  union {
    SitRenderNode *children[2];
    struct {
      SitRenderNode *child;
      SitRenderNode *displacement;
    };
  };
  SitColorChannel channels[2];
  graphene_size_t max;
  graphene_size_t scale;
  graphene_point_t offset;
};

static void
sit_displacement_node_finalize (SitRenderNode *node)
{
  SitDisplacementNode *self = (SitDisplacementNode *) node;
  SitRenderNodeClass *parent_class = g_type_class_peek (g_type_parent (SIT_TYPE_DISPLACEMENT_NODE));

  sit_render_node_unref (self->child);
  sit_render_node_unref (self->displacement);

  parent_class->finalize (node);
}

static float
get_channel (guint32         pixel,
             SitColorChannel channel)
{
  float alpha = (pixel >> 24) / 255.0;
  float result;

  if (channel == SIT_COLOR_CHANNEL_ALPHA)
    return alpha;
  
  if (alpha == 0.0f)
    return 0.0f;

  result = (pixel >> 8 * (2 - channel)) & 0xFF;
  result = result / 255.0f;
  /* unpremultiply */
  result /= alpha;
  return result;
}

static guint32
sample_image (guchar *image,
              gsize   width,
              gsize   height,
              gsize   stride,
              float   x,
              float   y)
{
  int ix, iy;

  ix = round (x);
  iy = round (y);

  if (ix < 0 || ix >= width ||
      iy < 0 || iy >= height)
    return 0; /* transparent */

  return *(guint32 *) (image + iy * stride + ix * sizeof (guint32));
}

static void
cairo_surface_get_device_matrix (cairo_surface_t *surface,
                                 cairo_matrix_t  *matrix)
{
  cairo_surface_get_device_scale (surface, &matrix->xx, &matrix->yy);
  cairo_surface_get_device_offset (surface, &matrix->x0, &matrix->y0);
  matrix->yx = matrix->xy = 0;
}

static void
get_matrix (cairo_pattern_t *pattern,
            cairo_surface_t *surface,
            cairo_matrix_t  *out_matrix)
{
  cairo_matrix_t pattern_matrix, surface_matrix;

  cairo_pattern_get_matrix (pattern, &pattern_matrix);
  cairo_surface_get_device_matrix (surface, &surface_matrix);

  DEBUG ("pattern: %g %g %g\n         %g %g %g\n",
           pattern_matrix.xx, pattern_matrix.yx, pattern_matrix.x0,
           pattern_matrix.yx, pattern_matrix.yy, pattern_matrix.y0);
  DEBUG ("surface: %g %g %g\n         %g %g %g\n",
           surface_matrix.xx, surface_matrix.yx, surface_matrix.x0,
           surface_matrix.yx, surface_matrix.yy, surface_matrix.y0);

  cairo_matrix_multiply (out_matrix, &pattern_matrix, &surface_matrix);
}

static void
apply_displacement (SitDisplacementNode *self,
                    cairo_surface_t     *image_surface,
                    cairo_pattern_t     *displacement_pattern)
{
  cairo_surface_t *d_surface, *d_image, *i_image;
  cairo_matrix_t d_matrix, i_matrix;
  guchar *d_data, *i_data;
  gsize x, y, d_width, d_height, d_stride, i_width, i_height, i_stride;
  double s, t;
  float h, v;
  guint32* pixel_data;

  cairo_pattern_get_surface (displacement_pattern, &d_surface);
  d_image = cairo_surface_map_to_image (d_surface, NULL);
  g_assert (cairo_image_surface_get_format (d_image) == CAIRO_FORMAT_ARGB32);
  get_matrix (displacement_pattern, d_surface, &d_matrix);
  d_data = cairo_image_surface_get_data (d_image);
  d_width = cairo_image_surface_get_width (d_image);
  d_height = cairo_image_surface_get_height (d_image);
  d_stride = cairo_image_surface_get_stride (d_image);
  DEBUG ("displacement image: %zu %zu\n", d_width, d_height);

  i_image = cairo_surface_map_to_image (image_surface, NULL);
  g_assert (cairo_image_surface_get_format (i_image) == CAIRO_FORMAT_ARGB32);
  cairo_surface_get_device_matrix (image_surface, &i_matrix);
  DEBUG ("image:   %g %g %g\n         %g %g %g\n",
           i_matrix.xx, i_matrix.yx, i_matrix.x0,
           i_matrix.yx, i_matrix.yy, i_matrix.y0);
  i_data = cairo_image_surface_get_data (i_image);
  i_width = cairo_image_surface_get_width (i_image);
  i_height = cairo_image_surface_get_height (i_image);
  i_stride = cairo_image_surface_get_stride (i_image);
  DEBUG ("child image: %zu %zu\n", i_width, i_height);

  cairo_matrix_invert (&d_matrix);

  for (y = 0; y < d_height; y++)
    {
      pixel_data = (guint32 *) d_data;
      for (x = 0; x < d_width; x++)
        {
          s = x;
          t = y;
          DEBUG ("pixel       : %08X\n", pixel_data[x]);
          DEBUG ("coordinate  : %zu %zu\n", x, y);
          cairo_matrix_transform_point (&d_matrix, &s, &t);
          DEBUG ("node space  : %g %g\n", s, t);
          h = get_channel (pixel_data[x], self->channels[0]);
          v = get_channel (pixel_data[x], self->channels[1]);
          DEBUG ("displacement: %g %g\n", h, v);
          h = CLAMP (self->scale.width * (h - self->offset.x), -self->max.width, self->max.width);
          v = CLAMP (self->scale.height * (v - self->offset.y), -self->max.height, self->max.height);
          DEBUG ("transformed : %g %g\n", h, v);
          s += h;
          t += v;
          DEBUG ("coordinate  : %g %g\n", s, t);
          cairo_matrix_transform_point (&i_matrix, &s, &t);
          DEBUG ("final       : %g %g\n", s, t);

          pixel_data[x] = sample_image (i_data, i_width, i_height, i_stride, s, t);
          DEBUG ("result      : %08X\n", pixel_data[x]);
        }
      d_data += d_stride;
    }

  cairo_surface_mark_dirty (d_image);
  cairo_surface_unmap_image (d_surface, d_image);
  /* https://gitlab.freedesktop.org/cairo/cairo/-/merge_requests/487 */
  cairo_surface_mark_dirty (d_surface);
  cairo_surface_unmap_image (image_surface, i_image);
}

static void
sit_displacement_node_draw (SitRenderNode *node,
                            cairo_t       *cr,
                            SitCairoData  *data)
{
  SitDisplacementNode *self = (SitDisplacementNode *) node;
  cairo_pattern_t *displacement;
  cairo_surface_t *child_surface;
  cairo_t *child_cr;
  graphene_rect_t child_bounds;

  child_bounds = node->bounds;
  graphene_rect_inset (&child_bounds, - self->max.width, - self->max.height);
  if (!sit_rect_intersection (&child_bounds, &self->child->bounds, &child_bounds))
    return;

  /* clip so the push_group() creates a smaller surface */
  sit_cairo_rect (cr, &node->bounds);
  cairo_clip (cr);
  if (sit_cairo_is_all_clipped (cr))
    return;

  cairo_push_group_with_content (cr, CAIRO_CONTENT_COLOR_ALPHA);
  sit_render_node_draw_full (self->displacement, cr, data);
  displacement = cairo_pop_group (cr);

  child_surface = sit_cairo_create_similar_surface (cr, CAIRO_CONTENT_COLOR_ALPHA, &child_bounds);
  child_cr = cairo_create (child_surface);
  sit_render_node_draw_full (self->child, child_cr, data);
  cairo_destroy (child_cr);

  apply_displacement (self, child_surface, displacement);

  cairo_set_source (cr, displacement);
  cairo_paint (cr);

  cairo_surface_destroy (child_surface);
  cairo_pattern_destroy (displacement);
}

static void
sit_cairo_region_grow (cairo_region_t *region,
                       int             grow_x,
                       int             grow_y)
{
  cairo_region_t *tmp;
  guint i, n;

  n = cairo_region_num_rectangles (region);
  tmp = cairo_region_create ();

  for (i = 0; i < n; i++)
    {
      cairo_rectangle_int_t rect;
      cairo_region_get_rectangle (region, i, &rect);
      rect.x -= grow_x;
      rect.y -= grow_y;
      rect.width += 2 * grow_x;
      rect.height += 2 * grow_y;
      cairo_region_union_rectangle (tmp ,&rect);
    }
  
  cairo_region_subtract (region, region);
  cairo_region_union (region, tmp);
  cairo_region_destroy (tmp);
}

static void
sit_displacement_node_diff (SitRenderNode *node1,
                            SitRenderNode *node2,
                            SitDiffData   *data)
{
  SitDisplacementNode *self1 = (SitDisplacementNode *) node1;
  SitDisplacementNode *self2 = (SitDisplacementNode *) node2;
  cairo_region_t *child_region, *displacement_region;

  if (!sit_rect_equal (&node1->bounds, &node2->bounds) ||
      self1->channels[0] != self2->channels[0] ||
      self1->channels[1] != self2->channels[1] ||
      !graphene_size_equal (&self1->max, &self2->max) ||
      !graphene_size_equal (&self1->scale, &self2->scale) ||
      !graphene_point_equal (&self1->offset, &self2->offset))
    {
      sit_render_node_diff_impossible (node1, node2, data);
      return;
    }

  child_region = cairo_region_create ();
  sit_render_node_diff (self1->child, self2->child, &(SitDiffData) { child_region, data->copies, data->surface });
  displacement_region = cairo_region_create ();
  sit_render_node_diff (self1->displacement, self2->displacement, &(SitDiffData) { displacement_region, data->copies, data->surface });
  cairo_region_union (child_region, displacement_region);
  sit_cairo_region_grow (child_region, ceilf (self1->max.width), ceilf (self1->max.height));
  cairo_region_union (data->region, child_region);

  cairo_region_destroy (displacement_region);
  cairo_region_destroy (child_region);
}

static SitRenderNode **
sit_displacement_node_get_children (SitRenderNode *node,
                                    gsize         *n_children)
{
  SitDisplacementNode *self = (SitDisplacementNode *) node;

  *n_children = G_N_ELEMENTS (self->children);

  return self->children;
}

static SitRenderNode *
sit_displacement_node_replay (SitRenderNode   *node,
                              SitRenderReplay *replay)
{
  SitDisplacementNode *self = (SitDisplacementNode *) node;
  SitRenderNode *result, *child, *displacement;

  child = sit_render_replay_filter_node (replay, self->child);
  displacement = sit_render_replay_filter_node (replay, self->displacement);

  if (displacement == NULL)
    displacement = sit_container_node_new (NULL, 0);
  if (child == NULL)
    child = sit_container_node_new (NULL, 0);

  if (child == self->child && displacement == self->displacement)
    result = sit_render_node_ref (node);
  else
    result = sit_displacement_node_new (&node->bounds, child, displacement, self->channels, &self->max, &self->scale, &self->offset);

  sit_render_node_unref (child);
  sit_render_node_unref (displacement);

  return result;
}

static void
sit_displacement_node_render_opacity (SitRenderNode  *node,
                                      SitOpacityData *data)
{
  SitDisplacementNode *self = (SitDisplacementNode *) node;
  SitOpacityData child_data = SIT_OPACITY_DATA_INIT_EMPTY (data->copies);

  sit_render_node_render_opacity (self->child, &child_data);

  if (!sit_rect_is_empty (&child_data.opaque))
    {
      graphene_rect_inset (&child_data.opaque, self->max.width, self->max.height);
      if (sit_rect_is_empty (&data->opaque))
        data->opaque = child_data.opaque;
      else
        sit_rect_coverage (&data->opaque, &child_data.opaque, &data->opaque);
    }
}

static void
sit_displacement_node_class_init (gpointer g_class,
                                  gpointer class_data)
{
  SitRenderNodeClass *node_class = g_class;

  node_class->node_type = SIT_DISPLACEMENT_NODE;

  node_class->finalize = sit_displacement_node_finalize;
  node_class->draw = sit_displacement_node_draw;
  node_class->diff = sit_displacement_node_diff;
  node_class->get_children = sit_displacement_node_get_children;
  node_class->replay = sit_displacement_node_replay;
  node_class->render_opacity = sit_displacement_node_render_opacity;
}

SIT_DEFINE_RENDER_NODE_TYPE (SitDisplacementNode, sit_displacement_node)

/*< private >
 * sit_displacement_node_new:
 * @bounds: The rectangle to apply to
 * @child: The child to displace
 * @displacement: The dissplacement mask
 * @channels: Which channels to usefor the displacement in horizontal and
 *   vertical direction respectively.
 * @max: The maximum displacement in units
 * @scale: The scale to apply to the displacement value
 * @offset: The offset to apply to the displacement value
 *
 * Creates a `SitRenderNode` that will displace the child according to the
 * displacement mask. This is modeled after [SVG's feDisplacementMap
 * filter](https://www.w3.org/TR/SVG11/filters.html#feDisplacementMapElement).
 *
 * The amount to displace is determine by sampling the displacement
 * at every coordinate, converting its value into the given colorstate and
 * applying the formula `value = scale * (value - offset)` and clamping the
 * resulting value to be between `-max` and `max`.
 *
 * Returns: (transfer full) (type SitDisplacementNode): A new `SitRenderNode`
 *
 * Since: 4.22
 */
SitRenderNode *
sit_displacement_node_new (const graphene_rect_t  *bounds,
                           SitRenderNode          *child,
                           SitRenderNode          *displacement,
                           const SitColorChannel   channels[2],
                           const graphene_size_t  *max,
                           const graphene_size_t  *scale,
                           const graphene_point_t *offset)
{
  SitDisplacementNode *self;
  SitRenderNode *node;

  g_return_val_if_fail (SIT_IS_RENDER_NODE (child), NULL);
  g_return_val_if_fail (SIT_IS_RENDER_NODE (displacement), NULL);
  g_return_val_if_fail (channels[0] < 4, NULL);
  g_return_val_if_fail (channels[1] < 4, NULL);
  g_return_val_if_fail (max->width > 0, NULL);
  g_return_val_if_fail (max->height > 0, NULL);

  self = sit_render_node_alloc (SIT_TYPE_DISPLACEMENT_NODE);
  node = (SitRenderNode *) self;
  node->bounds = *bounds;
  self->child = sit_render_node_ref (child);
  self->displacement = sit_render_node_ref (displacement);
  self->channels[0] = channels[0];
  self->channels[1] = channels[1];
  self->max = *max;
  self->scale = *scale;
  self->offset = *offset;

  node->preferred_depth = sit_render_node_get_preferred_depth (child);
  node->is_hdr = sit_render_node_is_hdr (child);
  if (child->fully_opaque)
    {
      graphene_rect_t child_opaque = child->bounds;
      graphene_rect_inset (&child_opaque, self->max.width, self->max.height);
      node->fully_opaque = sit_rect_contains_rect (&child_opaque, &node->bounds);
    }
  node->contains_subsurface_node = sit_render_node_contains_subsurface_node (child) ||
                                   sit_render_node_contains_subsurface_node (displacement);
  node->contains_paste_node = sit_render_node_contains_paste_node (child) ||
                              sit_render_node_contains_paste_node (displacement);

  return node;
}

/*< private >
 * sit_displacement_node_get_child:
 * @node: (type SitDisplacementNode): a displacement `SitRenderNode`
 *
 * Gets the child node that is getting displaced by the given @node.
 *
 * Returns: (transfer none): the child `SitRenderNode`
 *
 * Since: 4.22
 **/
SitRenderNode *
sit_displacement_node_get_child (const SitRenderNode *node)
{
  const SitDisplacementNode *self = (const SitDisplacementNode *) node;

  return self->child;
}

/*< private >
 * sit_displacement_node_get_displacement:
 * @node: (type SitDisplacementNode): a displacement `SitRenderNode`
 *
 * Gets the node that defines the displacement mask.
 *
 * Returns: (transfer none): the displacement `SitRenderNode`
 *
 * Since: 4.22
 **/
SitRenderNode *
sit_displacement_node_get_displacement (const SitRenderNode *node)
{
  const SitDisplacementNode *self = (const SitDisplacementNode *) node;

  return self->displacement;
}

const SitColorChannel *
sit_displacement_node_get_channels (const SitRenderNode *node)
{
  const SitDisplacementNode *self = (const SitDisplacementNode *) node;

  return self->channels;
}

const graphene_size_t *
sit_displacement_node_get_max (const SitRenderNode *node)
{
  const SitDisplacementNode *self = (const SitDisplacementNode *) node;

  return &self->max;
}

const graphene_size_t *
sit_displacement_node_get_scale (const SitRenderNode *node)
{
  const SitDisplacementNode *self = (const SitDisplacementNode *) node;

  return &self->scale;
}

const graphene_point_t *
sit_displacement_node_get_offset (const SitRenderNode *node)
{
  const SitDisplacementNode *self = (const SitDisplacementNode *) node;

  return &self->offset;
}

