/* sitoffload.c
 *
 * Copyright 2023 Red Hat, Inc.
 *
 * This file is free software; you can redistribute it and/or modify it under
 * the terms of the GNU Lesser General Public License as published by the Free
 * Software Foundation; either version 2.1 of the License, or (at your option)
 * any later version.
 *
 * This file is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE.  See the GNU Lesser General Public
 * License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

#include "config.h"

#include "sitoffloadprivate.h"

#include "sitclipnode.h"
#include "sitcolornodeprivate.h"
#include "sitcontainernodeprivate.h"
#include "sitdebugnode.h"
#include "sitrenderdebugprivate.h"
#include "sitisolationnode.h"
#include "sitopacitynode.h"
#include "sitrendernode.h"
#include "sitrectprivate.h"
#include "sitrendernodeprivate.h"
#include "sitroundedclipnode.h"
#include "sitroundedrectprivate.h"
#include "sitsubsurfacenode.h"
#include "sittexturenode.h"
#include "sittransformnode.h"
#include "sittransformprivate.h"

#include "sitrgbaprivate.h"
#include "sitsurfaceprivate.h"

#include <graphene.h>

typedef struct
{
  SitRoundedRect rect;
  guint is_rectilinear     : 1;
  guint is_fully_contained : 1;
  guint is_empty           : 1;
  guint is_complex         : 1;
} Clip;

struct _SitOffload
{
  SitSurface *surface;
  SitOffloadInfo *subsurfaces;
  gsize n_subsurfaces;

  GSList *transforms;
  GSList *clips;

  Clip *current_clip;
  const char *offload_impossible;

  SitOffloadInfo *last_info;
};

static SitDihedral
find_texture_transform (SitTransform *transform)
{
  SitDihedral dihedral;
  float sx, sy, dx, dy;

  g_assert (sit_transform_get_fine_category (transform) >= SIT_FINE_TRANSFORM_CATEGORY_2D_DIHEDRAL);

  sit_transform_to_dihedral (transform, &dihedral, &sx, &sy, &dx, &dy);

  return dihedral;
}

static gboolean
color_is_black (const SitColor *color)
{
  return color->red < 255.f / 65535.f &&
         color->green < 255.f / 65535.f &&
         color->blue < 255.f / 65535.f &&
         color->alpha > 65280.f / 65535.f;
}

static SitTexture *
find_texture_to_attach (SitOffload          *self,
                        const SitRenderNode *subsurface_node,
                        graphene_rect_t     *out_texture_rect,
                        graphene_rect_t     *out_source_rect,
                        gboolean            *has_background,
                        SitDihedral         *out_texture_transform)
{
  SitSubsurface *subsurface;
  const SitRenderNode *node;
  gboolean has_clip = FALSE;
  graphene_rect_t clip;
  SitTransform *transform = NULL;
  SitTexture *ret = NULL;

  *has_background = FALSE;
  *out_texture_transform = SIT_DIHEDRAL_NORMAL;

  subsurface = sit_subsurface_node_get_subsurface (subsurface_node);
  node = subsurface_node;

  for (;;)
    {
      switch ((int) SIT_RENDER_NODE_TYPE (node))
        {
        case SIT_RENDER_DEBUG_NODE:
          node = sit_debug_node_get_child (node);
          break;

        case SIT_SUBSURFACE_NODE:
          node = sit_subsurface_node_get_child (node);
          break;

        case SIT_OPACITY_NODE:
          if (sit_opacity_node_get_opacity (node) < 1.0)
            goto out;
          node = sit_opacity_node_get_child (node);
          break;

        case SIT_ISOLATION_NODE:
          node = sit_isolation_node_get_child (node);
          break;

        case SIT_CONTAINER_NODE:
          if (sit_container_node_get_n_children (node) == 1)
            {
              node = sit_container_node_get_child (node, 0);
              break;
            }
          else if (sit_container_node_get_n_children (node) == 2)
            {
              SitRenderNode *child = sit_container_node_get_child (node, 0);
              graphene_rect_t bounds;

              sit_transform_transform_bounds (transform, &child->bounds, &bounds);
              if (SIT_RENDER_NODE_TYPE (child) == SIT_COLOR_NODE &&
                  sit_rect_equal (&bounds, &subsurface_node->bounds) &&
                  color_is_black (sit_color_node_get_sit_color (child)))
                {
                  *has_background = TRUE;
                  node = sit_container_node_get_child (node, 1);
                  break;
                }
            }

          SIT_DISPLAY_NOTE_FOR (sit_surface_get_display (self->surface), OFFLOAD,
                             "[%p] 🗙 Too much content, container with %d children",
                             subsurface, sit_container_node_get_n_children (node));
          goto out;

        case SIT_TRANSFORM_NODE:
          {
            SitTransform *t = sit_transform_node_get_transform (node);

            if (sit_transform_get_fine_category (t) < SIT_FINE_TRANSFORM_CATEGORY_2D_DIHEDRAL)
              {
                char *s = sit_transform_to_string (t);
                SIT_DISPLAY_NOTE_FOR (sit_surface_get_display (self->surface), OFFLOAD,
                                   "[%p] 🗙 Transform %s is not dihedral",
                                   subsurface, s);
                g_free (s);
                goto out;
              }

            if (has_clip)
              {
                SitTransform *inv = sit_transform_invert (sit_transform_ref (t));
                sit_transform_transform_bounds (inv, &clip, &clip);
                sit_transform_unref (inv);
              }

            transform = sit_transform_transform (transform, sit_transform_ref (t));

            node = sit_transform_node_get_child (node);
          }
          break;

        case SIT_CLIP_NODE:
          {
            const graphene_rect_t *c = sit_clip_node_get_clip (node);

            if (has_clip)
              {
                if (!sit_rect_intersection (c, &clip, &clip))
                  {
                    SIT_DISPLAY_NOTE_FOR (sit_surface_get_display (self->surface), OFFLOAD,
                                       "[%p] 🗙 Empty clip", subsurface);
                    goto out;
                  }
              }
            else
              {
                sit_transform_transform_bounds (transform, &node->bounds, out_texture_rect);
                clip = *c;
                has_clip = TRUE;
              }

            node = sit_clip_node_get_child (node);
          }
          break;

        case SIT_TEXTURE_NODE:
          {
            SitTexture *texture = sit_texture_node_get_texture (node);
            int width, height;

            if (SIT_IS_MEMORY_TEXTURE (texture) &&
                !SIT_DISPLAY_NOTE_ENABLED_FOR (sit_surface_get_display (self->surface),
                                          FORCE_OFFLOAD))
              {
                SIT_DISPLAY_NOTE_FOR (sit_surface_get_display (self->surface), OFFLOAD,
                                   "[%p] 🗙 Memory texture", subsurface);
                goto out;
              }

            if (sit_transform_get_fine_category (transform) < SIT_FINE_TRANSFORM_CATEGORY_2D_DIHEDRAL)
              {
                char *s = sit_transform_to_string (transform);
                SIT_DISPLAY_NOTE_FOR (sit_surface_get_display (self->surface), OFFLOAD,
                                   "[%p] 🗙 Transform %s is not dihedral",
                                   subsurface, s);
                g_free (s);
                goto out;
              }

            width = sit_texture_get_width (texture);
            height = sit_texture_get_height (texture);

            *out_texture_transform = find_texture_transform (transform);

            if (sit_dihedral_swaps_xy (*out_texture_transform))
              {
                int tmp = width;
                width = height;
                height = tmp;
              }

            if (has_clip)
              {
                float dx = node->bounds.origin.x;
                float dy = node->bounds.origin.y;
                float sx = width / node->bounds.size.width;
                float sy = height / node->bounds.size.height;

                if (!sit_rect_intersection (&node->bounds, &clip, &clip))
                  {
                    SIT_DISPLAY_NOTE_FOR (sit_surface_get_display (self->surface), OFFLOAD,
                                       "[%p] 🗙 Empty clip", subsurface);
                    goto out;
                  }

                out_source_rect->origin.x = (clip.origin.x - dx) * sx;
                out_source_rect->origin.y = (clip.origin.y - dy) * sy;
                out_source_rect->size.width = clip.size.width * sx;
                out_source_rect->size.height = clip.size.height * sy;
              }
            else
              {
                sit_transform_transform_bounds (transform, &node->bounds, out_texture_rect);
                out_source_rect->origin.x = 0;
                out_source_rect->origin.y = 0;
                out_source_rect->size.width = width;
                out_source_rect->size.height = height;
              }

            ret = texture;
            goto out;
          }

        default:
          SIT_DISPLAY_NOTE_FOR (sit_surface_get_display (self->surface), OFFLOAD,
                             "[%p] 🗙 Only textures supported (found %s)",
                             subsurface, g_type_name_from_instance ((GTypeInstance *) node));
          goto out;
        }
    }

out:
  g_clear_pointer (&transform, sit_transform_unref);

  return ret;
}

static void
push_transform (SitOffload   *self,
                SitTransform *transform)
{
  if (self->transforms)
    {
      SitTransform *t = self->transforms->data;
      t = sit_transform_transform (sit_transform_ref (t), transform);
      self->transforms = g_slist_prepend (self->transforms, t);
    }
  else
    self->transforms = g_slist_prepend (NULL, sit_transform_ref (transform));
}

static void
pop_transform (SitOffload *self)
{
  GSList *l = self->transforms;
  SitTransform *t = l->data;

  g_assert (self->transforms != NULL);

  self->transforms = self->transforms->next;

  g_slist_free_1 (l);
  sit_transform_unref (t);
}

static inline void
transform_bounds (SitOffload            *self,
                  const graphene_rect_t *bounds,
                  graphene_rect_t       *rect)
{
  SitTransform *t = self->transforms ? self->transforms->data : NULL;

  sit_transform_transform_bounds (t, bounds, rect);
}

static inline gboolean
transform_rounded_rect (SitOffload       *self,
                        const SitRoundedRect *rect,
                        SitRoundedRect       *out_rect)
{
  SitTransform *t = self->transforms ? self->transforms->data : NULL;
  SitDihedral dihedral;
  float sx, sy, dx, dy;
  SitRoundedRect tmp;

  if (sit_transform_get_fine_category (t) < SIT_FINE_TRANSFORM_CATEGORY_2D_DIHEDRAL)
    return FALSE;

  sit_transform_to_dihedral (t, &dihedral, &sx, &sy, &dx, &dy);
  sit_rounded_rect_dihedral (&tmp, rect, dihedral);
  sit_rounded_rect_scale_affine (out_rect, &tmp, sx, sy, dx, dy);

  return TRUE;
}

static void
push_rect_clip (SitOffload           *self,
                const SitRoundedRect *rect)
{
  Clip *clip = g_new0 (Clip, 1);
  clip->rect = *rect;
  clip->is_rectilinear = sit_rounded_rect_is_rectilinear (rect);
  clip->is_empty = (rect->bounds.size.width == 0 || rect->bounds.size.height == 0);

  self->clips = g_slist_prepend (self->clips, clip);
  self->current_clip = self->clips->data;
}

static void
push_empty_clip (SitOffload *self)
{
  push_rect_clip (self, &SIT_ROUNDED_RECT_INIT (0, 0, 0, 0));
}

static void
push_contained_clip (SitOffload *self)
{
  Clip *current_clip = self->clips->data;
  Clip *clip = g_new0 (Clip, 1);

  clip->rect = current_clip->rect;
  clip->is_rectilinear = TRUE;
  clip->is_fully_contained = TRUE;

  self->clips = g_slist_prepend (self->clips, clip);
  self->current_clip = self->clips->data;
}

static void
push_complex_clip (SitOffload *self)
{
  Clip *current_clip = self->clips->data;
  Clip *clip = g_new0 (Clip, 1);

  clip->rect = current_clip->rect;
  clip->is_complex = TRUE;

  self->clips = g_slist_prepend (self->clips, clip);
  self->current_clip = self->clips->data;
}

static void
pop_clip (SitOffload *self)
{
  GSList *l = self->clips;
  Clip *clip = l->data;

  g_assert (self->clips != NULL);

  self->clips = self->clips->next;
  if (self->clips)
    self->current_clip = self->clips->data;

  g_slist_free_1 (l);
  g_free (clip);
}

static inline void
rounded_rect_get_inner (const SitRoundedRect *rect,
                        graphene_rect_t      *inner)
{
  float left = MAX (rect->corner[SIT_RECT_CORNER_TOP_LEFT].width, rect->corner[SIT_RECT_CORNER_BOTTOM_LEFT].width);
  float right = MAX (rect->corner[SIT_RECT_CORNER_TOP_RIGHT].width, rect->corner[SIT_RECT_CORNER_BOTTOM_RIGHT].width);
  float top = MAX (rect->corner[SIT_RECT_CORNER_TOP_LEFT].height, rect->corner[SIT_RECT_CORNER_TOP_RIGHT].height);
  float bottom = MAX (rect->corner[SIT_RECT_CORNER_BOTTOM_LEFT].height, rect->corner[SIT_RECT_CORNER_BOTTOM_RIGHT].height);

  inner->origin.x = rect->bounds.origin.x + left;
  inner->size.width = rect->bounds.size.width - (left + right);

  inner->origin.y = rect->bounds.origin.y + top;
  inner->size.height = rect->bounds.size.height - (top + bottom);
}

static inline gboolean
interval_contains (float p1, float w1,
                   float p2, float w2)
{
  if (p2 < p1)
    return FALSE;

  if (p2 + w2 > p1 + w1)
    return FALSE;

  return TRUE;
}

static gboolean
update_clip (SitOffload            *self,
             const graphene_rect_t *transformed_bounds)
{
  gboolean no_clip = FALSE;
  gboolean rect_clip = FALSE;

  if (self->current_clip->is_fully_contained ||
      self->current_clip->is_empty ||
      self->current_clip->is_complex)
    return FALSE;

  if (!sit_rect_intersects (&self->current_clip->rect.bounds, transformed_bounds))
    {
      push_empty_clip (self);
      return TRUE;
    }

  if (self->current_clip->is_rectilinear)
    {
      if (sit_rect_contains_rect (&self->current_clip->rect.bounds, transformed_bounds))
        no_clip = TRUE;
      else
        rect_clip = TRUE;
    }
  else if (sit_rounded_rect_contains_rect (&self->current_clip->rect, transformed_bounds))
    {
      no_clip = TRUE;
    }
  else
    {
      graphene_rect_t inner;

      rounded_rect_get_inner (&self->current_clip->rect, &inner);

      if (interval_contains (inner.origin.x, inner.size.width,
                             transformed_bounds->origin.x, transformed_bounds->size.width) ||
          interval_contains (inner.origin.y, inner.size.height,
                             transformed_bounds->origin.y, transformed_bounds->size.height))
        rect_clip = TRUE;
    }

  if (no_clip)
    {
      /* This node is completely contained inside the clip.
       * Record this fact on the clip stack, so we don't do
       * more work for child nodes.
       */
      push_contained_clip (self);
      return TRUE;
    }
  else if (rect_clip && !self->current_clip->is_rectilinear)
    {
      graphene_rect_t rect;

      /* The clip gets simpler for this node */

      if (sit_rect_intersection (&self->current_clip->rect.bounds, transformed_bounds, &rect))
        push_rect_clip (self, &SIT_ROUNDED_RECT_INIT_FROM_RECT (rect));
      else
        push_empty_clip (self);
      return TRUE;
    }

  return FALSE;
}

static SitOffloadInfo *
find_subsurface_info (SitOffload    *self,
                      SitSubsurface *subsurface)
{
  for (gsize i = 0; i < self->n_subsurfaces; i++)
    {
      SitOffloadInfo *info = &self->subsurfaces[i];
      if (info->subsurface == subsurface)
        return info;
    }

  return NULL;
}

static void
visit_node (SitOffload    *self,
            SitRenderNode *node);

static void
visit_children (SitOffload    *self,
                SitRenderNode *node)
{
  SitRenderNode **children;
  gsize i, n_children;

  children = sit_render_node_get_children (node, &n_children);

  for (i = 0; i < n_children; i++)
    {
      visit_node (self, children[i]);
    }
}

static void
visit_node (SitOffload    *self,
            SitRenderNode *node)
{
  gboolean has_clip;
  graphene_rect_t transformed_bounds;

  transform_bounds (self, &node->bounds, &transformed_bounds);

  for (gsize i = 0; i < self->n_subsurfaces; i++)
    {
      SitOffloadInfo *info = &self->subsurfaces[i];

      if (info->can_offload && info->can_raise)
        {
          if (sit_rect_intersects (&transformed_bounds, &info->texture_rect) ||
              sit_rect_intersects (&transformed_bounds, &info->background_rect))
            {
              SitRenderNodeType type = SIT_RENDER_NODE_TYPE (node);

              if (!sit_render_node_contains_subsurface_node (node) ||
                  (type != SIT_CONTAINER_NODE &&
                   type != SIT_TRANSFORM_NODE &&
                   type != SIT_CLIP_NODE &&
                   type != SIT_ROUNDED_CLIP_NODE &&
                   type != SIT_RENDER_DEBUG_NODE))
                {
                  if (sit_render_node_clears_background (node))
                    {
                      SIT_DISPLAY_NOTE_FOR (sit_surface_get_display (self->surface), OFFLOAD,
                                         "[%p]   Disabling because a %s clears the background",
                                         info->subsurface,
                                         g_type_name_from_instance ((GTypeInstance *) node));
                      info->can_offload = FALSE;
                    }
                  else
                    {
                      SIT_DISPLAY_NOTE_FOR (sit_surface_get_display (self->surface), OFFLOAD,
                                         "[%p]   Lowering because a %s overlaps",
                                         info->subsurface,
                                         g_type_name_from_instance ((GTypeInstance *) node));
                      info->can_raise = FALSE;
                    }
                }
            }
        }
    }

  if (!sit_render_node_contains_subsurface_node (node))
    return;

  has_clip = update_clip (self, &transformed_bounds);

  switch (SIT_RENDER_NODE_TYPE (node))
    {
    case SIT_BORDER_NODE:
    case SIT_CONIC_GRADIENT_NODE:
    case SIT_LINEAR_GRADIENT_NODE:
    case SIT_REPEATING_LINEAR_GRADIENT_NODE:
    case SIT_RADIAL_GRADIENT_NODE:
    case SIT_REPEATING_RADIAL_GRADIENT_NODE:
    case SIT_TEXT_NODE:
    case SIT_TEXTURE_NODE:
    case SIT_TEXTURE_SCALE_NODE:
    case SIT_CAIRO_NODE:
    case SIT_COLOR_NODE:
    case SIT_INSET_SHADOW_NODE:
    case SIT_OUTSET_SHADOW_NODE:
    case SIT_PASTE_NODE:
      /* no children */
      break;

    case SIT_CONTAINER_NODE:
      {
        SitRenderNode **children;
        gsize i, okay, n_children;
        const char *was_impossible = self->offload_impossible;

        children = sit_render_node_get_children (node, &n_children);

        if (!was_impossible &&
            (sit_render_node_clears_background (node) ||
             sit_render_node_get_copy_mode (node) != SIT_COPY_NONE))
          {
            for (okay = n_children; okay > 0; okay--)
              {
                if (sit_render_node_clears_background (children[okay - 1]))
                  {
                    self->offload_impossible = "Composite operations";
                    break;
                  }

                if (sit_render_node_get_copy_mode (children[okay - 1]) != SIT_COPY_NONE)
                  {
                    self->offload_impossible = "Copied contents";
                    okay--;
                    break;
                  }
              }
          }
        else
          okay = 0;

        for (i = 0; i < n_children ; i++)
          {
            if (i == okay)
              self->offload_impossible = was_impossible;

            visit_node (self, children[i]);
          }
      }
      break;

    case SIT_RENDER_DEBUG_NODE:
    case SIT_COPY_NODE:
    case SIT_ISOLATION_NODE:
      /* keep going */
      visit_children (self, node);
      break;

    case SIT_GL_SHADER_NODE:
    case SIT_BLEND_NODE:
    case SIT_BLUR_NODE:
    case SIT_COLOR_MATRIX_NODE:
    case SIT_OPACITY_NODE:
    case SIT_CROSS_FADE_NODE:
    case SIT_SHADOW_NODE:
    case SIT_REPEAT_NODE:
    case SIT_MASK_NODE:
    case SIT_FILL_NODE:
    case SIT_STROKE_NODE:
    case SIT_COMPONENT_TRANSFER_NODE:
    case SIT_COMPOSITE_NODE:
    case SIT_DISPLACEMENT_NODE:
    case SIT_ARITHMETIC_NODE:
      /* cannot offload */
      {
        const char *was_impossible = self->offload_impossible;
        self->offload_impossible = g_type_name_from_instance ((GTypeInstance *) node);
        visit_children (self, node);
        self->offload_impossible = was_impossible;
      }
      break;

    case SIT_CLIP_NODE:
      {
        const graphene_rect_t *clip = sit_clip_node_get_clip (node);
        graphene_rect_t transformed_clip;
        SitRoundedRect intersection;

        transform_bounds (self, clip, &transformed_clip);

        if (self->current_clip->is_rectilinear)
          {
            memset (&intersection.corner, 0, sizeof intersection.corner);
            if (sit_rect_intersection (&transformed_clip,
                                       &self->current_clip->rect.bounds,
                                       &intersection.bounds))
              push_rect_clip (self, &intersection);
            else
              push_empty_clip (self);
            visit_node (self, sit_clip_node_get_child (node));
            pop_clip (self);
          }
        else
          {
            SitRoundedRectIntersection intersect;

            intersect = sit_rounded_rect_intersect_with_rect (&self->current_clip->rect,
                                                              &transformed_clip,
                                                              &intersection);

            if (intersect == SIT_INTERSECTION_EMPTY)
              push_empty_clip (self);
            else if (intersect == SIT_INTERSECTION_NONEMPTY)
              push_rect_clip (self, &intersection);
            else
              push_complex_clip (self);
            visit_node (self, sit_clip_node_get_child (node));
            pop_clip (self);
          }
      }
      break;

    case SIT_ROUNDED_CLIP_NODE:
      {
        const SitRoundedRect *clip = sit_rounded_clip_node_get_clip (node);
        SitRoundedRect transformed_clip;

        if (!transform_rounded_rect (self, clip, &transformed_clip))
          {
            const char *was_impossible = self->offload_impossible;
            self->offload_impossible = "Non-dihedral transform";
            visit_node (self, sit_rounded_clip_node_get_child (node));
            self->offload_impossible = was_impossible;
          }
        else if (self->current_clip->is_rectilinear)
          {
            SitRoundedRect intersection;
            SitRoundedRectIntersection intersect;

            intersect = sit_rounded_rect_intersect_with_rect (&transformed_clip,
                                                              &self->current_clip->rect.bounds,
                                                              &intersection);

            if (intersect == SIT_INTERSECTION_EMPTY)
              push_empty_clip (self);
            else if (intersect == SIT_INTERSECTION_NONEMPTY)
              push_rect_clip (self, &intersection);
            else
              goto complex_clip;
            visit_node (self, sit_rounded_clip_node_get_child (node));
            pop_clip (self);
          }
        else
          {
complex_clip:
            if (sit_rounded_rect_contains_rect (&self->current_clip->rect, &transformed_clip.bounds))
              push_rect_clip (self, &transformed_clip);
            else
              push_complex_clip (self);
            visit_node (self, sit_rounded_clip_node_get_child (node));
            pop_clip (self);
          }
      }
      break;

    case SIT_TRANSFORM_NODE:
      push_transform (self, sit_transform_node_get_transform (node));
      visit_node (self, sit_transform_node_get_child (node));
      pop_transform (self);
      break;

    case SIT_SUBSURFACE_NODE:
      {
        SitSubsurface *subsurface = sit_subsurface_node_get_subsurface (node);
        SitTransform *transform;

        SitOffloadInfo *info = find_subsurface_info (self, subsurface);

        transform = self->transforms ? (SitTransform *) self->transforms->data : NULL;

        if (info == NULL)
          {
            SIT_DISPLAY_NOTE_FOR (sit_surface_get_display (self->surface), OFFLOAD,
                               "[%p] 🗙 Unknown subsurface",
                               subsurface);
          }
        else
          {
            info->n_nodes++;

            if (info->n_nodes > 1)
              {
                /* only print this message once, not once per node */
                if (info->n_nodes == 2)
                  SIT_DISPLAY_NOTE_FOR (sit_surface_get_display (self->surface), OFFLOAD,
                                     "[%p] 🗙 Multiple nodes referring to subsurface",
                                     subsurface);
                if (info->can_offload)
                  {
                    info->can_offload = FALSE;
                    info->can_raise = FALSE;
                  }
              }
            else if (self->offload_impossible)
              {
                SIT_DISPLAY_NOTE_FOR (sit_surface_get_display (self->surface), OFFLOAD,
                                   "[%p] 🗙 %s",
                                   subsurface, self->offload_impossible);
              }
            else if (!self->current_clip->is_fully_contained)
              {
                SIT_DISPLAY_NOTE_FOR (sit_surface_get_display (self->surface), OFFLOAD,
                                   "[%p] 🗙 Clipped",
                                   subsurface);
              }
            else if (sit_transform_get_fine_category (transform) < SIT_FINE_TRANSFORM_CATEGORY_2D_DIHEDRAL)
              {
                SIT_DISPLAY_NOTE_FOR (sit_surface_get_display (self->surface), OFFLOAD,
                                   "[%p] 🗙 Non-dihedral transform",
                                   subsurface);
              }
            else
              {
                gboolean has_background;
                float sx, sy, dx, dy;
                SitDihedral context_transform;
                SitDihedral inner_transform;

                sit_transform_to_dihedral (transform, &context_transform, &sx, &sy, &dx, &dy);

                info->texture = find_texture_to_attach (self, node, &info->texture_rect, &info->source_rect, &has_background, &inner_transform);
                if (info->texture)
                  {
                    info->transform = sit_dihedral_combine (context_transform, inner_transform);
                    info->can_offload = TRUE;
                    info->can_raise = TRUE;
                    transform_bounds (self, &info->texture_rect, &info->texture_rect);
                    info->has_background = has_background;
                    transform_bounds (self, &node->bounds, &info->background_rect);
                    if (self->last_info && self->last_info->subsurface != info->subsurface)
                      info->place_above = self->last_info->subsurface;
                    else
                      info->place_above = NULL;
                    self->last_info = info;
                  }
              }
          }
      }
      break;

    case SIT_NOT_A_RENDER_NODE:
    default:
      g_assert_not_reached ();
    break;
    }

  if (has_clip)
    pop_clip (self);
}

SitOffload *
sit_offload_new (SitSurface     *surface,
                 SitRenderNode  *root,
                 cairo_region_t *diff)
{
  SitOffload *self;

  self = g_new0 (SitOffload, 1);

  self->surface = surface;
  self->transforms = NULL;
  self->clips = NULL;

  self->last_info = NULL;

  self->n_subsurfaces = sit_surface_get_n_subsurfaces (self->surface);
  self->subsurfaces = g_new0 (SitOffloadInfo, self->n_subsurfaces);

  for (gsize i = 0; i < self->n_subsurfaces; i++)
    {
      SitOffloadInfo *info = &self->subsurfaces[i];
      graphene_rect_t rect;

      info->subsurface = sit_surface_get_subsurface (self->surface, i);
      info->was_offloaded = sit_subsurface_get_texture (info->subsurface) != NULL;
      info->was_above = sit_subsurface_is_above_parent (info->subsurface);
      info->had_background = sit_subsurface_get_background_rect (info->subsurface, &rect);
    }

  if (self->n_subsurfaces > 0 && sit_render_node_contains_subsurface_node (root))
    {
      push_rect_clip (self, &SIT_ROUNDED_RECT_INIT (0, 0,
                                                    sit_surface_get_width (surface),
                                                    sit_surface_get_height (surface)));
      visit_node (self, root);
      pop_clip (self);
    }

  for (gsize i = 0; i < self->n_subsurfaces; i++)
    {
      SitOffloadInfo *info = &self->subsurfaces[i];
      graphene_rect_t old_bounds;
      graphene_rect_t bounds;

      sit_subsurface_get_bounds (info->subsurface, &old_bounds);

      if (info->can_offload)
        {
          if (info->can_raise)
            info->is_offloaded = sit_subsurface_attach (info->subsurface,
                                                        info->texture,
                                                        &info->source_rect,
                                                        &info->texture_rect,
                                                        info->transform,
                                                        info->has_background ? &info->background_rect : NULL,
                                                        TRUE, NULL);
          else
            info->is_offloaded = sit_subsurface_attach (info->subsurface,
                                                        info->texture,
                                                        &info->source_rect,
                                                        &info->texture_rect,
                                                        info->transform,
                                                        info->has_background ? &info->background_rect : NULL,
                                                        info->place_above != NULL,
                                                        info->place_above);
        }
      else
        {
          info->is_offloaded = FALSE;
          if (info->was_offloaded)
            sit_subsurface_detach (info->subsurface);
        }

      info->is_above = info->is_offloaded && sit_subsurface_is_above_parent (info->subsurface);

      sit_subsurface_get_bounds (info->subsurface, &bounds);

      if (info->is_offloaded != info->was_offloaded ||
          info->is_above != info->was_above ||
          (info->is_offloaded && !sit_rect_equal (&bounds, &old_bounds)))
        {
          /* We changed things, need to invalidate everything */
          cairo_rectangle_int_t rect;

          if (info->is_offloaded)
            {
              sit_rect_to_cairo_grow (&bounds, &rect);
              cairo_region_union_rectangle (diff, &rect);
            }
          if (info->was_offloaded)
            {
              sit_rect_to_cairo_grow (&old_bounds, &rect);
              cairo_region_union_rectangle (diff, &rect);
            }
        }

    }

  return self;
}

void
sit_offload_free (SitOffload *self)
{
  g_free (self->subsurfaces);
  g_free (self);
}

SitOffloadInfo *
sit_offload_get_subsurface_info (SitOffload    *self,
                                 SitSubsurface *subsurface)
{
  return find_subsurface_info (self, subsurface);
}
