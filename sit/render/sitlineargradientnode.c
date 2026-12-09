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

#include "sitlineargradientnodeprivate.h"

#include "sitrendernodeprivate.h"
#include "sitrectprivate.h"
#include "sitcairogradientprivate.h"

#include "sit/display/sitcairoprivate.h"

G_LOCK_DEFINE_STATIC (rgba);

static SitRenderNode *
sit_render_node_replay_as_self (SitRenderNode   *node,
                                SitRenderReplay *replay)
{
  return sit_render_node_ref (node);
}

typedef struct _SitGradientNode SitGradientNode;
struct _SitGradientNode
{
  SitRenderNode render_node;
  SitGradient gradient;
};

/**
 * SitRepeatingLinearGradientNode:
 *
 * A render node for a repeating linear gradient.
 */

/**
 * SitLinearGradientNode:
 *
 * A render node for a linear gradient.
 */
struct _SitLinearGradientNode
{
  SitRenderNode render_node;
  SitGradient gradient;

  graphene_point_t start;
  graphene_point_t end;
};

struct _SitRepeatingLinearGradientNode
{
  SitLinearGradientNode parent;
};

static void
sit_linear_gradient_node_finalize (SitRenderNode *node)
{
  SitLinearGradientNode *self = (SitLinearGradientNode *) node;
  SitRenderNodeClass *parent_class = g_type_class_peek (g_type_parent (SIT_TYPE_LINEAR_GRADIENT_NODE));

  sit_gradient_clear (&self->gradient);

  parent_class->finalize (node);
}

gboolean
sit_linear_gradient_node_is_zero_length (SitRenderNode *node)
{
  SitLinearGradientNode *self = (SitLinearGradientNode *) node;

  return graphene_point_equal (&self->start, &self->end);
}

static void
add_color_stop_to_pattern (float          offset,
                           SitColorState *ccs,
                           float          values[4],
                           gpointer       data)
{
  cairo_pattern_t *pattern = data;

  cairo_pattern_add_color_stop_rgba (pattern, offset, values[0], values[1], values[2], values[3]);
}

static void
sit_linear_gradient_node_draw (SitRenderNode *node,
                               cairo_t       *cr,
                               SitCairoData  *data)
{
  SitLinearGradientNode *self = (SitLinearGradientNode *) node;
  SitGradient *gradient = &self->gradient;
  cairo_pattern_t *pattern;
  gsize n_stops;
  gsize i;

  if (sit_linear_gradient_node_is_zero_length (node))
    {
      switch (sit_gradient_get_repeat (gradient))
        {
        case SIT_REPEAT_NONE:
          return;

        case SIT_REPEAT_PAD:
          /* average first and last color stop */
          {
            SitColor color, start, end;
            SitColorState *interpolation = sit_gradient_get_interpolation (&self->gradient);
            sit_color_convert (&start,
                               interpolation,
                               sit_gradient_get_stop_color (&self->gradient, 0));
            sit_color_convert (&end,
                               interpolation,
                               sit_gradient_get_stop_color (&self->gradient, sit_gradient_get_n_stops (&self->gradient) - 1));
            sit_color_init (&color,
                            interpolation,
                            (float[4]) { 0.5 * (start.values[0] + end.values[0]),
                                         0.5 * (start.values[1] + end.values[1]),
                                         0.5 * (start.values[2] + end.values[2]),
                                         0.5 * (start.values[3] + end.values[3]) });
            sit_cairo_set_source_color (cr, data->ccs, &color);
            sit_cairo_rect (cr, &node->bounds);
            cairo_fill (cr);
          }
          break;

        case SIT_REPEAT_REPEAT:
        case SIT_REPEAT_REFLECT:
          {
            SitColor color;
            sit_gradient_get_average_color (gradient, &color);
            sit_cairo_set_source_color (cr, data->ccs, &color);
            sit_cairo_rect (cr, &node->bounds);
            cairo_fill (cr);
            sit_color_finish (&color);
            return;
          }

        default:
          g_assert_not_reached ();
          return;
        }
    }

  pattern = cairo_pattern_create_linear (self->start.x, self->start.y,
                                         self->end.x, self->end.y);

  if (sit_render_node_get_node_type (node) == SIT_REPEATING_LINEAR_GRADIENT_NODE)
    cairo_pattern_set_extend (pattern, CAIRO_EXTEND_REPEAT);
  else
    cairo_pattern_set_extend (pattern, sit_repeat_to_cairo (sit_gradient_get_repeat (gradient)));

  if (sit_gradient_get_stop_offset (gradient, 0) > 0.0)
    sit_cairo_pattern_add_color_stop_color (pattern,
                                            data->ccs,
                                            0.0,
                                            sit_gradient_get_stop_color (gradient, 0));

  n_stops = sit_gradient_get_n_stops (gradient);
  for (i = 0; i < n_stops; i++)
    {
      if (!sit_color_state_equal (sit_gradient_get_interpolation (gradient), data->ccs) ||
          sit_gradient_get_stop_transition_hint (gradient, i) != 0.5)
        sit_cairo_interpolate_color_stops (data->ccs,
                                           sit_gradient_get_interpolation (gradient),
                                           sit_gradient_get_hue_interpolation (gradient),
                                           i > 0 ? sit_gradient_get_stop_offset (gradient, i - 1) : 0,
                                           i > 0 ? sit_gradient_get_stop_color (gradient, i - 1) : sit_gradient_get_stop_color (gradient, i),
                                           sit_gradient_get_stop_offset (gradient, i),
                                           sit_gradient_get_stop_color (gradient, i),
                                           i > 0 ? sit_gradient_get_stop_transition_hint (gradient, i) : 0.5,
                                           add_color_stop_to_pattern,
                                           pattern);

      sit_cairo_pattern_add_color_stop_color (pattern,
                                              data->ccs,
                                              sit_gradient_get_stop_offset (gradient, i),
                                              sit_gradient_get_stop_color (gradient, i));
    }

  if (sit_gradient_get_stop_offset (gradient, n_stops - 1) < 1.0)
    {
      if (!sit_color_state_equal (sit_gradient_get_interpolation (gradient), data->ccs))
        sit_cairo_interpolate_color_stops (data->ccs,
                                           sit_gradient_get_interpolation (gradient),
                                           sit_gradient_get_hue_interpolation (gradient),
                                           sit_gradient_get_stop_offset (gradient, n_stops - 1),
                                           sit_gradient_get_stop_color (gradient, n_stops - 1),
                                           1,
                                           sit_gradient_get_stop_color (gradient, n_stops - 1),
                                           0.5,
                                           add_color_stop_to_pattern,
                                           pattern);

      sit_cairo_pattern_add_color_stop_color (pattern,
                                              data->ccs,
                                              1.0,
                                              sit_gradient_get_stop_color (gradient, n_stops - 1));
    }

  cairo_set_source (cr, pattern);
  cairo_pattern_destroy (pattern);

  sit_cairo_rect (cr, &node->bounds);
  cairo_fill (cr);
}

static void
sit_linear_gradient_node_diff (SitRenderNode *node1,
                               SitRenderNode *node2,
                               SitDiffData   *data)
{
  SitLinearGradientNode *self1 = (SitLinearGradientNode *) node1;
  SitLinearGradientNode *self2 = (SitLinearGradientNode *) node2;

  if (sit_rect_equal (&node1->bounds, &node2->bounds) &&
      graphene_point_equal (&self1->start, &self2->start) &&
      graphene_point_equal (&self1->end, &self2->end) &&
      sit_gradient_equal (&self1->gradient, &self2->gradient))
    return;

  sit_render_node_diff_impossible (node1, node2, data);
}

static void
sit_linear_gradient_node_class_init (gpointer g_class,
                                     gpointer class_data)
{
  SitRenderNodeClass *node_class = g_class;

  node_class->node_type = SIT_LINEAR_GRADIENT_NODE;

  node_class->finalize = sit_linear_gradient_node_finalize;
  node_class->draw = sit_linear_gradient_node_draw;
  node_class->diff = sit_linear_gradient_node_diff;
  node_class->replay = sit_render_node_replay_as_self;
}

SIT_DEFINE_RENDER_NODE_TYPE (SitLinearGradientNode, sit_linear_gradient_node)

static void
sit_repeating_linear_gradient_node_class_init (gpointer g_class,
                                               gpointer class_data)
{
  SitRenderNodeClass *node_class = g_class;

  node_class->node_type = SIT_REPEATING_LINEAR_GRADIENT_NODE;

  node_class->finalize = sit_linear_gradient_node_finalize;
  node_class->draw = sit_linear_gradient_node_draw;
  node_class->diff = sit_linear_gradient_node_diff;
  node_class->replay = sit_render_node_replay_as_self;
}

SIT_DEFINE_RENDER_NODE_TYPE (SitRepeatingLinearGradientNode, sit_repeating_linear_gradient_node)

/**
 * sit_linear_gradient_node_new:
 * @bounds: the rectangle to render the linear gradient into
 * @start: the point at which the linear gradient will begin
 * @end: the point at which the linear gradient will finish
 * @color_stops: (array length=n_color_stops): a pointer to an array of
 *   `SitColorStop` defining the gradient. The offsets of all color stops
 *   must be increasing. The first stop's offset must be >= 0 and the last
 *   stop's offset must be <= 1.
 * @n_color_stops: the number of elements in @color_stops
 *
 * Creates a `SitRenderNode` that will create a linear gradient from the given
 * points and color stops, and render that into the area given by @bounds.
 *
 * Returns: (transfer full) (type SitLinearGradientNode): A new `SitRenderNode`
 */
SitRenderNode *
sit_linear_gradient_node_new (const graphene_rect_t  *bounds,
                              const graphene_point_t *start,
                              const graphene_point_t *end,
                              const SitColorStop     *color_stops,
                              gsize                   n_color_stops)
{
  SitRenderNode *node;
  SitGradient *gradient;

  g_return_val_if_fail (bounds != NULL, NULL);
  g_return_val_if_fail (start != NULL, NULL);
  g_return_val_if_fail (end != NULL, NULL);
  g_return_val_if_fail (color_stops != NULL, NULL);
  g_return_val_if_fail (n_color_stops >= 2, NULL);

  gradient = sit_gradient_new ();
  sit_gradient_add_color_stops (gradient, color_stops, n_color_stops);

  node = sit_linear_gradient_node_new2 (bounds, start, end, gradient);

  sit_gradient_free (gradient);

  return node;
}

/*< private >
 * sit_linear_gradient_node_new2:
 * @bounds: the rectangle to render the linear gradient into
 * @start: the point at which the linear gradient will begin
 * @end: the point at which the linear gradient will finish
 * @gradient: the gradient specification
 *
 * Creates a `SitRenderNode` that will create a linear gradient
 * from the given points and gradient specification, and render
 * that into the area given by @bounds.
 *
 * Returns: (transfer full) (type SitLinearGradientNode): A new `SitRenderNode`
 */
SitRenderNode *
sit_linear_gradient_node_new2 (const graphene_rect_t   *bounds,
                               const graphene_point_t  *start,
                               const graphene_point_t  *end,
                               const SitGradient       *gradient)
{
  SitLinearGradientNode *self;
  SitRenderNode *node;

  g_return_val_if_fail (bounds != NULL, NULL);
  g_return_val_if_fail (start != NULL, NULL);
  g_return_val_if_fail (end != NULL, NULL);
  g_return_val_if_fail (gradient != NULL, NULL);

  if (sit_gradient_get_repeat (gradient) == SIT_REPEAT_REPEAT)
    self = sit_render_node_alloc (SIT_TYPE_REPEATING_LINEAR_GRADIENT_NODE);
  else
    self = sit_render_node_alloc (SIT_TYPE_LINEAR_GRADIENT_NODE);
  node = (SitRenderNode *) self;

  sit_rect_init_from_rect (&node->bounds, bounds);
  sit_rect_normalize (&node->bounds);
  graphene_point_init_from_point (&self->start, start);
  graphene_point_init_from_point (&self->end, end);

  sit_gradient_init_copy (&self->gradient, gradient);

  node->fully_opaque = sit_gradient_is_opaque (gradient);
  node->preferred_depth = sit_color_state_get_depth (sit_gradient_get_interpolation (gradient));
  node->is_hdr = sit_color_state_is_hdr (sit_gradient_get_interpolation (gradient));

  return node;
}

/**
 * sit_repeating_linear_gradient_node_new:
 * @bounds: the rectangle to render the linear gradient into
 * @start: the point at which the linear gradient will begin
 * @end: the point at which the linear gradient will finish
 * @color_stops: (array length=n_color_stops): a pointer to an array of
 * `SitColorStop` defining the gradient. The offsets of all color stops
 *   must be increasing. The first stop's offset must be >= 0 and the last
 *   stop's offset must be <= 1.
 * @n_color_stops: the number of elements in @color_stops
 *
 * Creates a `SitRenderNode` that will create a repeating linear gradient
 * from the given points and color stops, and render that into the area
 * given by @bounds.
 *
 * Returns: (transfer full) (type SitRepeatingLinearGradientNode): A new `SitRenderNode`
 */
SitRenderNode *
sit_repeating_linear_gradient_node_new (const graphene_rect_t  *bounds,
                                        const graphene_point_t *start,
                                        const graphene_point_t *end,
                                        const SitColorStop     *color_stops,
                                        gsize                   n_color_stops)
{
  SitGradient *gradient;
  SitRenderNode *node;

  g_return_val_if_fail (bounds != NULL, NULL);
  g_return_val_if_fail (start != NULL, NULL);
  g_return_val_if_fail (end != NULL, NULL);
  g_return_val_if_fail (color_stops != NULL, NULL);
  g_return_val_if_fail (n_color_stops >= 2, NULL);

  gradient = sit_gradient_new ();
  sit_gradient_add_color_stops (gradient, color_stops, n_color_stops);
  sit_gradient_set_repeat (gradient, SIT_REPEAT_REPEAT);

  node = sit_linear_gradient_node_new2 (bounds, start, end, gradient);

  sit_gradient_free (gradient);

  return node;
}

/**
 * sit_linear_gradient_node_get_start:
 * @node: (type SitLinearGradientNode): a `SitRenderNode` for a linear gradient
 *
 * Retrieves the initial point of the linear gradient.
 *
 * Returns: (transfer none): the initial point
 */
const graphene_point_t *
sit_linear_gradient_node_get_start (const SitRenderNode *node)
{
  const SitLinearGradientNode *self = (const SitLinearGradientNode *) node;

  return &self->start;
}

/**
 * sit_linear_gradient_node_get_end:
 * @node: (type SitLinearGradientNode): a `SitRenderNode` for a linear gradient
 *
 * Retrieves the final point of the linear gradient.
 *
 * Returns: (transfer none): the final point
 */
const graphene_point_t *
sit_linear_gradient_node_get_end (const SitRenderNode *node)
{
  const SitLinearGradientNode *self = (const SitLinearGradientNode *) node;

  return &self->end;
}

/**
 * sit_linear_gradient_node_get_n_color_stops:
 * @node: (type SitLinearGradientNode): a `SitRenderNode` for a linear gradient
 *
 * Retrieves the number of color stops in the gradient.
 *
 * Returns: the number of color stops
 */
gsize
sit_linear_gradient_node_get_n_color_stops (const SitRenderNode *node)
{
  const SitLinearGradientNode *self = (const SitLinearGradientNode *) node;

  return sit_gradient_get_n_stops (&self->gradient);
}

/**
 * sit_linear_gradient_node_get_color_stops:
 * @node: (type SitLinearGradientNode): a `SitRenderNode` for a linear gradient
 * @n_stops: (out) (optional): the number of color stops in the returned array
 *
 * Retrieves the color stops in the gradient.
 *
 * Returns: (array length=n_stops): the color stops in the gradient
 */
const SitColorStop *
sit_linear_gradient_node_get_color_stops (const SitRenderNode *node,
                                          gsize               *n_stops)
{
  SitLinearGradientNode *self = (SitLinearGradientNode *) node;
  const SitColorStop *stops;

  G_LOCK (rgba);

  stops = sit_gradient_get_color_stops (&self->gradient, n_stops);

  G_UNLOCK (rgba);

  return stops;
}

/*< private >
 * sit_gradient_node_get_gradient:
 * @node: a `SitRenderNode` for a gradient
 *
 * Retrieves the gradient specification.
 *
 * Returns: the gradient specification
 */
const SitGradient *
sit_gradient_node_get_gradient (const SitRenderNode *node)
{
  const SitGradientNode *self = (const SitGradientNode *) node;

  return &self->gradient;
}
