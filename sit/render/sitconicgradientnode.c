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

#include "sitconicgradientnodeprivate.h"

#include "sitrendernodeprivate.h"
#include "sitrectprivate.h"
#include "sitcairogradientprivate.h"

#include "sit/display/sitcairoprivate.h"

G_LOCK_DEFINE_STATIC (rgba);

/**
 * SitConicGradientNode:
 *
 * A render node for a conic gradient.
 */

struct _SitConicGradientNode
{
  SitRenderNode render_node;
  SitGradient gradient;

  graphene_point_t center;
  float rotation;
  float angle;
};

static void
sit_conic_gradient_node_finalize (SitRenderNode *node)
{
  SitConicGradientNode *self = (SitConicGradientNode *) node;
  SitRenderNodeClass *parent_class = g_type_class_peek (g_type_parent (SIT_TYPE_CONIC_GRADIENT_NODE));

  sit_gradient_clear (&self->gradient);

  parent_class->finalize (node);
}

#define DEG_TO_RAD(x)          ((x) * (G_PI / 180.f))

static void
_cairo_mesh_pattern_set_corner_rgba (cairo_pattern_t *pattern,
                                     guint            corner_num,
                                     const float      color[4])
{
  cairo_mesh_pattern_set_corner_color_rgba (pattern, corner_num, color[0], color[1], color[2], color[3]);
}

static void
project (double  angle,
         double  radius,
         double *x_out,
         double *y_out)
{
  double x, y;

#ifdef HAVE_SINCOS
  sincos (angle, &y, &x);
#else
  x = cos (angle);
  y = sin (angle);
#endif
  *x_out = radius * x;
  *y_out = radius * y;
}

static void
sit_conic_gradient_node_add_patch (cairo_pattern_t *pattern,
                                   float            radius,
                                   float            start_angle,
                                   const float      start_color[4],
                                   float            end_angle,
                                   const float      end_color[4])
{
  double x, y;

  cairo_mesh_pattern_begin_patch (pattern);

  cairo_mesh_pattern_move_to  (pattern, 0, 0);
  project (start_angle, radius, &x, &y);
  cairo_mesh_pattern_line_to  (pattern, x, y);
  project (end_angle, radius, &x, &y);
  cairo_mesh_pattern_line_to  (pattern, x, y);
  cairo_mesh_pattern_line_to  (pattern, 0, 0);

  _cairo_mesh_pattern_set_corner_rgba (pattern, 0, start_color);
  _cairo_mesh_pattern_set_corner_rgba (pattern, 1, start_color);
  _cairo_mesh_pattern_set_corner_rgba (pattern, 2, end_color);
  _cairo_mesh_pattern_set_corner_rgba (pattern, 3, end_color);

  cairo_mesh_pattern_end_patch (pattern);
}

static void
sit_rgba_color_interpolate (SitRGBA       *dest,
                            const SitRGBA *src1,
                            const SitRGBA *src2,
                            double         progress)
{
  double alpha = src1->alpha * (1.0 - progress) + src2->alpha * progress;

  dest->alpha = alpha;
  if (alpha == 0)
    {
      dest->red = src1->red * (1.0 - progress) + src2->red * progress;
      dest->green = src1->green * (1.0 - progress) + src2->green * progress;
      dest->blue = src1->blue * (1.0 - progress) + src2->blue * progress;
    }
  else
    {
      dest->red = (src1->red * src1->alpha * (1.0 - progress) + src2->red * src2->alpha * progress) / alpha;
      dest->green = (src1->green * src1->alpha * (1.0 - progress) + src2->green * src2->alpha * progress) / alpha;
      dest->blue = (src1->blue * src1->alpha * (1.0 - progress) + src2->blue * src2->alpha * progress) / alpha;
    }
}

static void
add_color_stop_to_array (float    offset,
                         SitColorState *ccs,
                         float    values[4],
                         gpointer data)
{
  GArray *stops = data;
  SitGradientStop stop;

  stop.offset = offset;
  sit_color_init (&stop.color, ccs, values);

  g_array_append_val (stops, stop);
}

static void
sit_conic_gradient_node_draw (SitRenderNode *node,
                              cairo_t       *cr,
                              SitCairoData  *data)
{
  SitConicGradientNode *self = (SitConicGradientNode *) node;
  cairo_pattern_t *pattern;
  graphene_point_t corner;
  float radius;
  gsize i;
  GArray *stops;
  SitGradient *gradient = &self->gradient;

  pattern = cairo_pattern_create_mesh ();
  graphene_rect_get_top_right (&node->bounds, &corner);
  radius = graphene_point_distance (&self->center, &corner, NULL, NULL);
  graphene_rect_get_bottom_right (&node->bounds, &corner);
  radius = MAX (radius, graphene_point_distance (&self->center, &corner, NULL, NULL));
  graphene_rect_get_bottom_left (&node->bounds, &corner);
  radius = MAX (radius, graphene_point_distance (&self->center, &corner, NULL, NULL));
  graphene_rect_get_top_left (&node->bounds, &corner);
  radius = MAX (radius, graphene_point_distance (&self->center, &corner, NULL, NULL));

  gsize n_stops = sit_gradient_get_n_stops (gradient);
  const SitGradientStop *orig_stops = sit_gradient_get_stops (gradient);

  stops = g_array_new (FALSE, TRUE, sizeof (SitGradientStop));
  g_array_set_clear_func (stops, (GDestroyNotify) clear_stop);

  if (sit_color_state_equal (sit_gradient_get_interpolation (gradient), data->ccs))
    {
      for (i = 0; i < n_stops; i++)
        {
          g_array_append_val (stops, orig_stops[i]);
          /* take a ref, since clear_stop removes one */
          sit_color_state_ref (orig_stops[i].color.color_state);
        }
    }
  else
    {
      g_array_append_val (stops, orig_stops[0]);

      for (i = 1; i < n_stops; i++)
        {
          sit_cairo_interpolate_color_stops (data->ccs,
                                             sit_gradient_get_interpolation (gradient),
                                             sit_gradient_get_hue_interpolation (gradient),
                                             orig_stops[i-1].offset, &orig_stops[i-1].color,
                                             orig_stops[i].offset, &orig_stops[i].color,
                                             orig_stops[i].transition_hint,
                                             add_color_stop_to_array,
                                             stops);
          g_array_append_val (stops, orig_stops[i]);
          /* take a ref, since clear_stop removes one */
          sit_color_state_ref (orig_stops[i].color.color_state);
        }
    }

  for (i = 0; i <= stops->len; i++)
    {
      SitGradientStop *stop1 = &g_array_index (stops, SitGradientStop, MAX (i, 1) - 1);
      SitGradientStop *stop2 = &g_array_index (stops, SitGradientStop, MIN (i, stops->len - 1));
      double offset1 = i > 0 ? stop1->offset : 0;
      double offset2 = i < n_stops ? stop2->offset : 1;
      double transition_hint = i > 0 && i < n_stops ? stop2->transition_hint : 0.5;
      double start_angle, end_angle;
      float color1[4];
      float color2[4];
      double exp;

      offset1 = offset1 * 360 + self->rotation - 90;
      offset2 = offset2 * 360 + self->rotation - 90;

      sit_color_to_float (&stop1->color, data->ccs, color1);
      sit_color_to_float (&stop2->color, data->ccs, color2);

      if (transition_hint <= 0)
        exp = 0;
      else if (transition_hint >= 1)
        exp = INFINITY;
      else if (transition_hint == 0.5)
        exp = 1;
      else
        exp = - M_LN2 / logf (transition_hint);

      for (start_angle = offset1; start_angle < offset2; start_angle = end_angle)
        {
          float f, C;
          float start_color[4], end_color[4];

          end_angle = (floor (start_angle / 45) + 1) * 45;
          end_angle = MIN (end_angle, offset2);

          f = (start_angle - offset1) / (offset2 - offset1);
          if (transition_hint <= 0)
            C = 1;
          else if (transition_hint >= 1)
            C = 0;
          else if (transition_hint == 0.5)
            C = f;
          else
            C = powf (f, exp);

          sit_rgba_color_interpolate ((SitRGBA *) &start_color,
                                      (const SitRGBA *) &color1,
                                      (const SitRGBA *) &color2,
                                      C);

          f = (end_angle - offset1) / (offset2 - offset1);
          if (transition_hint <= 0)
            C = 1;
          else if (transition_hint >= 1)
            C = 0;
          else if (transition_hint == 0.5)
            C = f;
          else
            C = powf (f, exp);

          sit_rgba_color_interpolate ((SitRGBA *) &end_color,
                                      (const SitRGBA *) &color1,
                                      (const SitRGBA *) &color2,
                                      C);

          sit_conic_gradient_node_add_patch (pattern,
                                             radius,
                                             DEG_TO_RAD (start_angle),
                                             start_color,
                                             DEG_TO_RAD (end_angle),
                                             end_color);
        }
    }

  g_array_unref (stops);

  cairo_pattern_set_extend (pattern, CAIRO_EXTEND_PAD);

  sit_cairo_rect (cr, &node->bounds);
  cairo_translate (cr, self->center.x, self->center.y);
  cairo_set_source (cr, pattern);
  cairo_fill (cr);

  cairo_pattern_destroy (pattern);
}

static void
sit_conic_gradient_node_diff (SitRenderNode *node1,
                              SitRenderNode *node2,
                              SitDiffData   *data)
{
  SitConicGradientNode *self1 = (SitConicGradientNode *) node1;
  SitConicGradientNode *self2 = (SitConicGradientNode *) node2;

  if (!sit_rect_equal (&node1->bounds, &node2->bounds) ||
      !graphene_point_equal (&self1->center, &self2->center) ||
      self1->rotation != self2->rotation ||
      !sit_gradient_equal (&self1->gradient, &self2->gradient))
    {
      sit_render_node_diff_impossible (node1, node2, data);
    }
}

static SitRenderNode *
sit_render_node_replay_as_self (SitRenderNode   *node,
                                SitRenderReplay *replay)
{
  return sit_render_node_ref (node);
}

static void
sit_conic_gradient_node_class_init (gpointer g_class,
                                    gpointer class_data)
{
  SitRenderNodeClass *node_class = g_class;

  node_class->node_type = SIT_CONIC_GRADIENT_NODE;

  node_class->finalize = sit_conic_gradient_node_finalize;
  node_class->draw = sit_conic_gradient_node_draw;
  node_class->diff = sit_conic_gradient_node_diff;
  node_class->replay = sit_render_node_replay_as_self;
}

SIT_DEFINE_RENDER_NODE_TYPE (SitConicGradientNode, sit_conic_gradient_node)

/**
 * sit_conic_gradient_node_new:
 * @bounds: the bounds of the node
 * @center: the center of the gradient
 * @rotation: the rotation of the gradient in degrees
 * @color_stops: (array length=n_color_stops): a pointer to an array of
 *   `SitColorStop` defining the gradient. The offsets of all color stops
 *   must be increasing. The first stop's offset must be >= 0 and the last
 *   stop's offset must be <= 1.
 * @n_color_stops: the number of elements in @color_stops
 *
 * Creates a `SitRenderNode` that draws a conic gradient.
 *
 * The conic gradient
 * starts around @center in the direction of @rotation. A rotation of 0 means
 * that the gradient points up. Color stops are then added clockwise.
 *
 * Returns: (transfer full) (type SitConicGradientNode): A new `SitRenderNode`
 */
SitRenderNode *
sit_conic_gradient_node_new (const graphene_rect_t  *bounds,
                             const graphene_point_t *center,
                             float                   rotation,
                             const SitColorStop     *color_stops,
                             gsize                   n_color_stops)
{
  SitGradient *gradient;
  SitRenderNode *node;

  g_return_val_if_fail (bounds != NULL, NULL);
  g_return_val_if_fail (center != NULL, NULL);
  g_return_val_if_fail (color_stops != NULL, NULL);
  g_return_val_if_fail (n_color_stops >= 2, NULL);
  g_return_val_if_fail (color_stops[0].offset >= 0, NULL);

  gradient = sit_gradient_new ();
  sit_gradient_add_color_stops (gradient, color_stops, n_color_stops);

  node = sit_conic_gradient_node_new2 (bounds,
                                       center, rotation,
                                       gradient);

  sit_gradient_free (gradient);

  return node;
}

/*< private >
 * sit_conic_gradient_node_new2:
 * @bounds: the bounds of the node
 * @center: the center of the gradient
 * @rotation: the rotation of the gradient in degrees
 * @gradient: the gradient specification
 *
 * Creates a `SitRenderNode` that draws a conic gradient.
 *
 * The conic gradient
 * starts around @center in the direction of @rotation. A rotation of 0 means
 * that the gradient points up. Color stops are then added clockwise.
 *
 * Returns: (transfer full) (type SitConicGradientNode): A new `SitRenderNode`
 */
SitRenderNode *
sit_conic_gradient_node_new2 (const graphene_rect_t   *bounds,
                              const graphene_point_t  *center,
                              float                    rotation,
                              const SitGradient       *gradient)
{
  SitConicGradientNode *self;
  SitRenderNode *node;

  g_return_val_if_fail (bounds != NULL, NULL);
  g_return_val_if_fail (center != NULL, NULL);

  self = sit_render_node_alloc (SIT_TYPE_CONIC_GRADIENT_NODE);
  node = (SitRenderNode *) self;

  sit_rect_init_from_rect (&node->bounds, bounds);
  sit_rect_normalize (&node->bounds);
  graphene_point_init_from_point (&self->center, center);

  self->rotation = rotation;

  sit_gradient_init_copy (&self->gradient, gradient);

  node->fully_opaque = sit_gradient_is_opaque (gradient);
  node->preferred_depth = sit_color_state_get_depth (sit_gradient_get_interpolation (gradient));
  node->is_hdr = sit_color_state_is_hdr (sit_gradient_get_interpolation (gradient));

  self->angle = 90.f - self->rotation;
  self->angle = G_PI * self->angle / 180.f;
  self->angle = fmodf (self->angle, 2.f * G_PI);
  if (self->angle < 0.f)
    self->angle += 2.f * G_PI;

  return node;
}

/**
 * sit_conic_gradient_node_get_n_color_stops:
 * @node: (type SitConicGradientNode): a `SitRenderNode` for a conic gradient
 *
 * Retrieves the number of color stops in the gradient.
 *
 * Returns: the number of color stops
 */
gsize
sit_conic_gradient_node_get_n_color_stops (const SitRenderNode *node)
{
  const SitConicGradientNode *self = (const SitConicGradientNode *) node;

  return sit_gradient_get_n_stops (&self->gradient);
}

/**
 * sit_conic_gradient_node_get_color_stops:
 * @node: (type SitConicGradientNode): a `SitRenderNode` for a conic gradient
 * @n_stops: (out) (optional): the number of color stops in the returned array
 *
 * Retrieves the color stops in the gradient.
 *
 * Returns: (array length=n_stops): the color stops in the gradient
 */
const SitColorStop *
sit_conic_gradient_node_get_color_stops (const SitRenderNode *node,
                                         gsize               *n_stops)
{
  SitConicGradientNode *self = (SitConicGradientNode *) node;
  const SitColorStop *stops;

  G_LOCK (rgba);

  stops = sit_gradient_get_color_stops (&self->gradient, n_stops);

  G_UNLOCK (rgba);

  return stops;
}

/**
 * sit_conic_gradient_node_get_center:
 * @node: (type SitConicGradientNode): a `SitRenderNode` for a conic gradient
 *
 * Retrieves the center pointer for the gradient.
 *
 * Returns: the center point for the gradient
 */
const graphene_point_t *
sit_conic_gradient_node_get_center (const SitRenderNode *node)
{
  const SitConicGradientNode *self = (const SitConicGradientNode *) node;

  return &self->center;
}

/**
 * sit_conic_gradient_node_get_rotation:
 * @node: (type SitConicGradientNode): a `SitRenderNode` for a conic gradient
 *
 * Retrieves the rotation for the gradient in degrees.
 *
 * Returns: the rotation for the gradient
 */
float
sit_conic_gradient_node_get_rotation (const SitRenderNode *node)
{
  const SitConicGradientNode *self = (const SitConicGradientNode *) node;

  return self->rotation;
}

/**
 * sit_conic_gradient_node_get_angle:
 * @node: (type SitConicGradientNode): a `SitRenderNode` for a conic gradient
 *
 * Retrieves the angle for the gradient in radians, normalized in [0, 2 * PI].
 *
 * The angle is starting at the top and going clockwise, as expressed
 * in the css specification:
 *
 *     angle = 90 - sit_conic_gradient_node_get_rotation()
 *
 * Returns: the angle for the gradient
 *
 * Since: 4.2
 */
float
sit_conic_gradient_node_get_angle (const SitRenderNode *node)
{
  const SitConicGradientNode *self = (const SitConicGradientNode *) node;

  return self->angle;
}
