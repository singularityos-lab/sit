/*
 * Copyright 2023, Red Hat, Inc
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

#include "sitrendernodeattach.h"
#include "sit/render.h"
#include "sit/render/sitrendernodeprivate.h"
#include "sit/render/sitarithmeticnodeprivate.h"
#include "sit/render/sitblendnodeprivate.h"
#include "sit/render/sitcolormatrixnodeprivate.h"
#include "sit/render/sitcomponenttransfernodeprivate.h"
#include "sit/render/sitdisplacementnodeprivate.h"
#include "sit/display/sitsurfaceprivate.h"
#include "sit/display/sitsubsurfaceprivate.h"


static SitRenderNode *
node_attach (const SitRenderNode *node,
             SitSurface          *surface,
             int                 *idx)
{
  SitRenderNode *child, *res;

  switch (SIT_RENDER_NODE_TYPE (node))
    {
    case SIT_CAIRO_NODE:
    case SIT_COLOR_NODE:
    case SIT_LINEAR_GRADIENT_NODE:
    case SIT_REPEATING_LINEAR_GRADIENT_NODE:
    case SIT_RADIAL_GRADIENT_NODE:
    case SIT_REPEATING_RADIAL_GRADIENT_NODE:
    case SIT_CONIC_GRADIENT_NODE:
    case SIT_BORDER_NODE:
    case SIT_TEXTURE_NODE:
    case SIT_TEXTURE_SCALE_NODE:
    case SIT_INSET_SHADOW_NODE:
    case SIT_OUTSET_SHADOW_NODE:
    case SIT_TEXT_NODE:
    case SIT_PASTE_NODE:
      return sit_render_node_ref ((SitRenderNode *)node);

    case SIT_TRANSFORM_NODE:
      child = node_attach (sit_transform_node_get_child (node), surface, idx);
      res = sit_transform_node_new (child, sit_transform_node_get_transform (node));
      sit_render_node_unref (child);
      return res;

    case SIT_OPACITY_NODE:
      child = node_attach (sit_opacity_node_get_child (node), surface, idx);
      res = sit_opacity_node_new (child, sit_opacity_node_get_opacity (node));
      sit_render_node_unref (child);
      return res;

    case SIT_COLOR_MATRIX_NODE:
      child = node_attach (sit_color_matrix_node_get_child (node), surface, idx);
      res = sit_color_matrix_node_new2 (child,
                                        sit_color_matrix_node_get_color_state (node),
                                        sit_color_matrix_node_get_color_matrix (node),
                                        sit_color_matrix_node_get_color_offset (node));
      sit_render_node_unref (child);
      return res;

    case SIT_REPEAT_NODE:
      child = node_attach (sit_repeat_node_get_child (node), surface, idx);
      res = sit_repeat_node_new (&node->bounds, child, sit_repeat_node_get_child_bounds (node));
      sit_render_node_unref (child);
      return res;

    case SIT_CONTAINER_NODE:
      {
        SitRenderNode **children = g_newa (SitRenderNode *, sit_container_node_get_n_children (node));
        for (int i = 0; i < sit_container_node_get_n_children (node); i++)
          children[i] = node_attach (sit_container_node_get_child (node, i), surface, idx);
        res = sit_container_node_new (children, sit_container_node_get_n_children (node));
        for (int i = 0; i < sit_container_node_get_n_children (node); i++)
          sit_render_node_unref (children[i]);
        return res;
      }

    case SIT_CLIP_NODE:
      child = node_attach (sit_clip_node_get_child (node), surface, idx);
      res = sit_clip_node_new (child, sit_clip_node_get_clip (node));
      sit_render_node_unref (child);
      return res;

    case SIT_ROUNDED_CLIP_NODE:
      child = node_attach (sit_rounded_clip_node_get_child (node), surface, idx);
      res = sit_rounded_clip_node_new (child, sit_rounded_clip_node_get_clip (node));
      sit_render_node_unref (child);
      return res;

    case SIT_SHADOW_NODE:
      {
        SitShadow *shadows = g_newa (SitShadow, sit_shadow_node_get_n_shadows (node));
        for (int i = 0; i < sit_shadow_node_get_n_shadows (node); i++)
          shadows[i] = *sit_shadow_node_get_shadow (node, i);
        child = node_attach (sit_shadow_node_get_child (node), surface, idx);
        res = sit_shadow_node_new (child, shadows, sit_shadow_node_get_n_shadows (node));
        sit_render_node_unref (child);
        return res;
      }

    case SIT_BLEND_NODE:
      {
        SitRenderNode *top, *bottom;
        bottom = node_attach (sit_blend_node_get_bottom_child (node), surface, idx);
        top = node_attach (sit_blend_node_get_top_child (node), surface, idx);
        res = sit_blend_node_new2 (bottom, top, sit_blend_node_get_color_state (node), sit_blend_node_get_blend_mode (node));
        sit_render_node_unref (bottom);
        sit_render_node_unref (top);
        return res;
      }

    case SIT_CROSS_FADE_NODE:
      {
        SitRenderNode *start, *end;
        start = node_attach (sit_cross_fade_node_get_start_child (node), surface, idx);
        end = node_attach (sit_cross_fade_node_get_end_child (node), surface, idx);
        res = sit_cross_fade_node_new (start, end, sit_cross_fade_node_get_progress (node));
        sit_render_node_unref (start);
        sit_render_node_unref (end);
        return res;
      }

    case SIT_BLUR_NODE:
      child = node_attach (sit_blur_node_get_child (node), surface, idx);
      res = sit_blur_node_new (child, sit_blur_node_get_radius (node));
      sit_render_node_unref (child);
      return res;

    case SIT_RENDER_DEBUG_NODE:
      child = node_attach (sit_debug_node_get_child (node), surface, idx);
      res = sit_debug_node_new (child, g_strdup (sit_debug_node_get_message (node)));
      sit_render_node_unref (child);
      return res;

    case SIT_GL_SHADER_NODE:
      {
G_GNUC_BEGIN_IGNORE_DEPRECATIONS
        SitRenderNode **children;

        children = g_newa (SitRenderNode *, sit_gl_shader_node_get_n_children (node));
        for (int i = 0; i < sit_gl_shader_node_get_n_children (node); i++)
          children[i] = node_attach (sit_gl_shader_node_get_child (node, i), surface, idx);
        res = sit_gl_shader_node_new (sit_gl_shader_node_get_shader (node),
                                      &node->bounds,
                                      sit_gl_shader_node_get_args (node),
                                      children,
                                      sit_gl_shader_node_get_n_children (node));
        for (int i = 0; i < sit_gl_shader_node_get_n_children (node); i++)
          sit_render_node_unref (children[i]);
        return res;
G_GNUC_END_IGNORE_DEPRECATIONS
      }

    case SIT_MASK_NODE:
      {
        SitRenderNode *source, *mask;
        source = node_attach (sit_mask_node_get_source (node), surface, idx);
        mask = node_attach (sit_mask_node_get_mask (node), surface, idx);
        res = sit_mask_node_new (source, mask, sit_mask_node_get_mask_mode (node));
        sit_render_node_unref (source);
        sit_render_node_unref (mask);
        return res;
      }

    case SIT_FILL_NODE:
      child = node_attach (sit_fill_node_get_child (node), surface, idx);
      res = sit_fill_node_new (child,
                               sit_fill_node_get_path (node),
                               sit_fill_node_get_fill_rule (node));
      sit_render_node_unref (child);
      return res;

    case SIT_STROKE_NODE:
      child = node_attach (sit_stroke_node_get_child (node), surface, idx);
      res = sit_stroke_node_new (child,
                                 sit_stroke_node_get_path (node),
                                 sit_stroke_node_get_stroke (node));
      sit_render_node_unref (child);
      return res;

    case SIT_SUBSURFACE_NODE:
      {
        SitSubsurface *subsurface;

        g_assert_null (sit_subsurface_node_get_subsurface (node));

        if (*idx == -1)
          subsurface = sit_surface_create_subsurface (surface);
        else
          {
            subsurface = sit_surface_get_subsurface (surface, *idx);
            (*idx)++;
          }
        child = node_attach (sit_subsurface_node_get_child (node), surface, idx);
        res = sit_subsurface_node_new (child, subsurface);
        sit_render_node_unref (child);
        return res;
      }

    case SIT_COMPONENT_TRANSFER_NODE:
      child = node_attach (sit_component_transfer_node_get_child (node), surface, idx);
      res = sit_component_transfer_node_new2 (child,
                                              sit_component_transfer_node_get_color_state (node),
                                              sit_component_transfer_node_get_transfer (node, 0),
                                              sit_component_transfer_node_get_transfer (node, 1),
                                              sit_component_transfer_node_get_transfer (node, 2),
                                              sit_component_transfer_node_get_transfer (node, 3));
      sit_render_node_unref (child);
      return res;

    case SIT_COPY_NODE:
      child = node_attach (sit_copy_node_get_child (node), surface, idx);
      res = sit_copy_node_new (child);
      sit_render_node_unref (child);
      return res;

    case SIT_COMPOSITE_NODE:
      {
        SitRenderNode *mask;
        child = node_attach (sit_composite_node_get_child (node), surface, idx);
        mask = node_attach (sit_composite_node_get_mask (node), surface, idx);
        res = sit_composite_node_new (child, mask, sit_composite_node_get_operator (node));
        sit_render_node_unref (child);
        sit_render_node_unref (mask);
        return res;
      }

    case SIT_ISOLATION_NODE:
      child = node_attach (sit_isolation_node_get_child (node), surface, idx);
      res = sit_isolation_node_new (child, sit_isolation_node_get_isolations (node));
      sit_render_node_unref (child);
      return res;

    case SIT_DISPLACEMENT_NODE:
      {
        SitRenderNode *displacement;
        graphene_rect_t bounds;
        sit_render_node_get_bounds ((SitRenderNode *) node, &bounds);
        child = node_attach (sit_displacement_node_get_child (node), surface, idx);
        displacement = node_attach (sit_displacement_node_get_displacement (node), surface, idx);
        res = sit_displacement_node_new (&bounds,
                                         child,
                                         displacement,
                                         sit_displacement_node_get_channels (node),
                                         sit_displacement_node_get_max (node),
                                         sit_displacement_node_get_scale (node),
                                         sit_displacement_node_get_offset (node));
        sit_render_node_unref (child);
        sit_render_node_unref (displacement);
        return res;
      }

    case SIT_ARITHMETIC_NODE:
      {
        SitRenderNode *first, *second;
        float k1, k2, k3, k4;
        graphene_rect_t bounds;
        SitColorState *color_state;

        sit_render_node_get_bounds ((SitRenderNode *) node, &bounds);

        first = node_attach (sit_arithmetic_node_get_first_child (node), surface, idx);
        second = node_attach (sit_arithmetic_node_get_second_child (node), surface, idx);
        sit_arithmetic_node_get_factors (node, &k1, &k2, &k3, &k4);
        color_state = sit_arithmetic_node_get_color_state (node);

        res = sit_arithmetic_node_new (&bounds, first, second, color_state, k1, k2, k3, k4);
        sit_render_node_unref (first);
        sit_render_node_unref (second);
        return res;
      }

    case SIT_NOT_A_RENDER_NODE:
    default:
      g_assert_not_reached ();
    }
}

/* Find all the subsurface nodes in the given tree, and attach them
 * to a subsurface of the given surface. If the surface already has
 * subsurfaces, we assume that we are just reattaching, and that the
 * nodes are still in the same order. Otherwise, we create new
 * subsurfaces.
 */
SitRenderNode *
sit_render_node_attach (const SitRenderNode *node,
                        SitSurface          *surface)
{
  int idx;

  if (sit_surface_get_n_subsurfaces (surface) > 0)
    idx = 0;
  else
    idx = -1;

  return node_attach (node, surface, &idx);
}
