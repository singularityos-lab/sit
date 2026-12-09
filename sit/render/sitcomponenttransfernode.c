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

#include "sitcomponenttransfernodeprivate.h"

#include "sitcomponenttransferprivate.h"
#include "sitrendernodeprivate.h"
#include "sitrenderreplay.h"
#include "sitrectprivate.h"

#include "sit/display/sitcairoprivate.h"

/**
 * SitComponentTransferNode:
 *
 * A render node for applying a `SitComponentTransfer` for each color
 * component of the child node.
 *
 * Since: 4.20
 */
struct _SitComponentTransferNode
{
  SitRenderNode render_node;

  SitRenderNode *child;
  SitColorState *color_state;
  SitComponentTransfer transfer[4];
};

static void
sit_component_transfer_node_finalize (SitRenderNode *node)
{
  SitComponentTransferNode *self = (SitComponentTransferNode *) node;
  SitRenderNodeClass *parent_class = g_type_class_peek (g_type_parent (SIT_TYPE_COMPONENT_TRANSFER_NODE));

  sit_render_node_unref (self->child);
  sit_color_state_unref (self->color_state);

  sit_component_transfer_clear (&self->transfer[SIT_COLOR_CHANNEL_RED]);
  sit_component_transfer_clear (&self->transfer[SIT_COLOR_CHANNEL_GREEN]);
  sit_component_transfer_clear (&self->transfer[SIT_COLOR_CHANNEL_BLUE]);
  sit_component_transfer_clear (&self->transfer[SIT_COLOR_CHANNEL_ALPHA]);

  parent_class->finalize (node);
}

static void
sit_component_transfer_node_draw (SitRenderNode *node,
                                  cairo_t       *cr,
                                  SitCairoData  *data)
{
  SitComponentTransferNode *self = (SitComponentTransferNode *) node;
  int width, height;
  cairo_surface_t *surface;
  cairo_t *cr2;
  guchar *pixels;
  gsize stride;
  guint32 pixel;
  float r, g, b, a;
  cairo_pattern_t *pattern;
  gboolean cs_equal;
  SitColor c, l;

  width = ceil (node->bounds.size.width);
  height = ceil (node->bounds.size.height);

  surface = cairo_image_surface_create (CAIRO_FORMAT_ARGB32, width, height);

  cr2 = cairo_create (surface);
  sit_render_node_draw_full (self->child, cr2, data);
  cairo_destroy (cr2);

  pixels = cairo_image_surface_get_data (surface);
  stride = cairo_image_surface_get_stride (surface);

  cs_equal = sit_color_state_equal (data->ccs, self->color_state);

  for (guint y = 0; y < height; y++)
    {
      for (guint x = 0; x < width; x++)
        {
          pixel = *(guint32 *)(pixels + y * stride + 4 * x);

          a = ((pixel >> 24) & 0xff) / 255.;
          r = ((pixel >> 16) & 0xff) / 255.;
          g = ((pixel >> 8) & 0xff) / 255.;
          b = ((pixel >> 0) & 0xff) / 255.;

          if (a != 0)
            {
              r /= a;
              g /= a;
              b /= a;
            }

          if (!cs_equal)
            {
              sit_color_init (&c, data->ccs, (float[]) { r, g, b, a });
              sit_color_convert (&l, self->color_state, &c);

              r = l.r;
              g = l.g;
              b = l.b;
              a = l.a;
            }

          r = sit_component_transfer_apply (&self->transfer[SIT_COLOR_CHANNEL_RED], r);
          g = sit_component_transfer_apply (&self->transfer[SIT_COLOR_CHANNEL_GREEN], g);
          b = sit_component_transfer_apply (&self->transfer[SIT_COLOR_CHANNEL_BLUE], b);
          a = sit_component_transfer_apply (&self->transfer[SIT_COLOR_CHANNEL_ALPHA], a);

          if (!cs_equal)
            {
              sit_color_init (&l, self->color_state, (float[]) { r, g, b, a });
              sit_color_convert (&c, data->ccs, &l);

              r = c.r;
              g = c.g;
              b = c.b;
              a = c.a;
            }

          r *= a;
          g *= a;
          b *= a;

          pixel = (guint32) CLAMP ((int) roundf (a * 255), 0, 255) << 24 |
                  (guint32) CLAMP ((int) roundf (r * 255), 0, 255) << 16 |
                  (guint32) CLAMP ((int) roundf (g * 255), 0, 255) << 8 |
                  (guint32) CLAMP ((int) roundf (b * 255), 0, 255) << 0;

          *(guint32 *)(pixels + y * stride + 4 * x) = pixel;
        }
    }

  cairo_surface_mark_dirty (surface);

  pattern = cairo_pattern_create_for_surface (surface);
  cairo_pattern_set_extend (pattern, CAIRO_EXTEND_PAD);

  cairo_set_source (cr, pattern);
  cairo_pattern_destroy (pattern);
  cairo_surface_destroy (surface);

  sit_cairo_rect (cr, &node->bounds);
  cairo_fill (cr);
}

static gboolean
sit_component_transfer_node_can_diff (const SitRenderNode *node1,
                                      const SitRenderNode *node2)
{
  SitComponentTransferNode *self1 = (SitComponentTransferNode *) node1;
  SitComponentTransferNode *self2 = (SitComponentTransferNode *) node2;

  return sit_color_state_equal (self1->color_state, self2->color_state) &&
         sit_component_transfer_equal (&self1->transfer[SIT_COLOR_CHANNEL_RED], &self2->transfer[SIT_COLOR_CHANNEL_RED]) &&
         sit_component_transfer_equal (&self1->transfer[SIT_COLOR_CHANNEL_GREEN], &self2->transfer[SIT_COLOR_CHANNEL_GREEN]) &&
         sit_component_transfer_equal (&self1->transfer[SIT_COLOR_CHANNEL_BLUE], &self2->transfer[SIT_COLOR_CHANNEL_BLUE]) &&
         sit_component_transfer_equal (&self1->transfer[SIT_COLOR_CHANNEL_ALPHA], &self2->transfer[SIT_COLOR_CHANNEL_ALPHA]);
}

static void
sit_component_transfer_node_diff (SitRenderNode *node1,
                                  SitRenderNode *node2,
                                  SitDiffData   *data)
{
  SitComponentTransferNode *self1 = (SitComponentTransferNode *) node1;
  SitComponentTransferNode *self2 = (SitComponentTransferNode *) node2;

  if (sit_component_transfer_node_can_diff (node1, node2))
    sit_render_node_diff (self1->child, self2->child, data);

  sit_render_node_diff_impossible (node1, node2, data);
}

static SitRenderNode **
sit_component_transfer_node_get_children (SitRenderNode *node,
                                          gsize         *n_children)
{
  SitComponentTransferNode *self = (SitComponentTransferNode *) node;

  *n_children = 1;

  return &self->child;
}

static SitRenderNode *
sit_component_transfer_node_replay (SitRenderNode   *node,
                                    SitRenderReplay *replay)
{
  SitComponentTransferNode *self = (SitComponentTransferNode *) node;
  SitRenderNode *result, *child;

  child = sit_render_replay_filter_node (replay, self->child);

  if (child == NULL)
    return NULL;

  if (child == self->child)
    result = sit_render_node_ref (node);
  else
    result = sit_component_transfer_node_new2 (child,
                                               self->color_state,
                                               &self->transfer[SIT_COLOR_CHANNEL_RED],
                                               &self->transfer[SIT_COLOR_CHANNEL_GREEN],
                                               &self->transfer[SIT_COLOR_CHANNEL_BLUE],
                                               &self->transfer[SIT_COLOR_CHANNEL_ALPHA]);

  sit_render_node_unref (child);

  return result;
}

static void
sit_component_transfer_node_class_init (gpointer g_class,
                                        gpointer class_data)
{
  SitRenderNodeClass *node_class = g_class;

  node_class->node_type = SIT_COMPONENT_TRANSFER_NODE;

  node_class->finalize = sit_component_transfer_node_finalize;
  node_class->draw = sit_component_transfer_node_draw;
  node_class->can_diff = sit_component_transfer_node_can_diff;
  node_class->diff = sit_component_transfer_node_diff;
  node_class->get_children = sit_component_transfer_node_get_children;
  node_class->replay = sit_component_transfer_node_replay;
}

SIT_DEFINE_RENDER_NODE_TYPE (SitComponentTransferNode, sit_component_transfer_node)

/*< private >
 * sit_component_transfer_node_new2:
 * @child: The child to apply component transfers to
 * @color_state: the color state to operate in
 * @r: transfer for the red component
 * @g: transfer for the green component
 * @b: transfer for the blue component
 * @a: transfer for the alpha component
 *
 * Creates a render node that will apply component
 * transfers to a child node.
 *
 * Returns: (transfer full) (type SitComponentTransferNode): A new `SitRenderNode`
 *
 * Since: 4.22
 */
SitRenderNode *
sit_component_transfer_node_new2 (SitRenderNode              *child,
                                  SitColorState              *color_state,
                                  const SitComponentTransfer *r,
                                  const SitComponentTransfer *g,
                                  const SitComponentTransfer *b,
                                  const SitComponentTransfer *a)
{
  SitComponentTransferNode *self;
  SitRenderNode *node;

  g_return_val_if_fail (SIT_IS_RENDER_NODE (child), NULL);
  g_return_val_if_fail (SIT_IS_DEFAULT_COLOR_STATE (color_state), NULL);

  self = sit_render_node_alloc (SIT_TYPE_COMPONENT_TRANSFER_NODE);
  node = (SitRenderNode *) self;
  node->fully_opaque = FALSE;

  self->child = sit_render_node_ref (child);

  self->color_state = sit_color_state_ref (color_state);

  sit_component_transfer_init_copy (&self->transfer[SIT_COLOR_CHANNEL_RED], r);
  sit_component_transfer_init_copy (&self->transfer[SIT_COLOR_CHANNEL_GREEN], g);
  sit_component_transfer_init_copy (&self->transfer[SIT_COLOR_CHANNEL_BLUE], b);
  sit_component_transfer_init_copy (&self->transfer[SIT_COLOR_CHANNEL_ALPHA], a);

  sit_rect_init_from_rect (&node->bounds, &child->bounds);

  node->preferred_depth = sit_render_node_get_preferred_depth (child);
  node->is_hdr = sit_render_node_is_hdr (child);
  node->fully_opaque = sit_render_node_is_fully_opaque (child) &&
                       sit_component_transfer_apply (a, 1) >= 1;
  node->contains_subsurface_node = sit_render_node_contains_subsurface_node (child);
  node->contains_paste_node = sit_render_node_contains_paste_node (child);

  return node;
}

/**
 * sit_component_transfer_node_new:
 * @child: The child to apply component transfers to
 * @r: transfer for the red component
 * @g: transfer for the green component
 * @b: transfer for the blue component
 * @a: transfer for the alpha component
 *
 * Creates a render node that will apply component
 * transfers to a child node.
 *
 * Returns: (transfer full) (type SitComponentTransferNode): A new `SitRenderNode`
 *
 * Since: 4.20
 */
SitRenderNode *
sit_component_transfer_node_new (SitRenderNode              *child,
                                 const SitComponentTransfer *r,
                                 const SitComponentTransfer *g,
                                 const SitComponentTransfer *b,
                                 const SitComponentTransfer *a)
{
  return sit_component_transfer_node_new2 (child, SIT_COLOR_STATE_SRGB, r, g, b, a);
}

/**
 * sit_component_transfer_node_get_child:
 * @node: (type SitComponentTransferNode): a component transfer `SitRenderNode`
 *
 * Gets the child node that is getting drawn by the given @node.
 *
 * Returns: (transfer none): the child `SitRenderNode`
 *
 * Since: 4.20
 */
SitRenderNode *
sit_component_transfer_node_get_child (const SitRenderNode *node)
{
  const SitComponentTransferNode *self = (const SitComponentTransferNode *) node;

  return self->child;
}

/**
 * sit_component_transfer_node_get_transfer:
 * @node: (type SitComponentTransferNode): a component transfer `SitRenderNode`
 * @component: the component to get the transfer for
 *
 * Gets the component transfer for one of the components.
 *
 * Returns: (transfer none): the `SitComponentTransfer`
 *
 * Since: 4.20
 */
const SitComponentTransfer *
sit_component_transfer_node_get_transfer (const SitRenderNode *node,
                                          SitColorChannel      component)
{
  const SitComponentTransferNode *self = (const SitComponentTransferNode *) node;

  g_return_val_if_fail (component < 4, NULL);

  return &self->transfer[component];
}

/*< private >
 * sit_component_transfer_node_get_color_state:
 * @node: (type SitArithmeticNode): a `SitRenderNode`
 *
 * Retrieves the color state of the @node.
 *
 * Returns: (transfer none): the color state
 */
SitColorState *
sit_component_transfer_node_get_color_state (const SitRenderNode *node)
{
  const SitComponentTransferNode *self = (const SitComponentTransferNode *) node;

  return self->color_state;
}
