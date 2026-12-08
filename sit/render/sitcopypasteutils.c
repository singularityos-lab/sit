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

#include "sitcopypasteutilsprivate.h"

#include "sitclipnode.h"
#include "sitcolornode.h"
#include "sitcontainernode.h"
#include "sitcopynode.h"
#include "sitisolationnode.h"
#include "sitopacitynode.h"
#include "sitpastenode.h"
#include "sitrenderreplay.h"
#include "sittransform.h"
#include "sittransformnode.h"

#ifdef SIT_COMPILATION
#include "sitrendernodeprivate.h"
#endif

typedef struct _PartialNode PartialNode;
struct _PartialNode
{
  SitRenderNodeType node_type;
  union {
    GPtrArray *container;
    SitTransform *transform;
  };
  const PartialNode *next;
};

typedef struct _Copy Copy;
struct _Copy {
  const PartialNode *nodes_copied;
  const Copy *next_copy;
};

typedef struct {
  const PartialNode *nodes;
  const Copy *copies;
} Recording;

static SitRenderNode *
replay_partial_node (const PartialNode *replay)
{
  SitRenderNode *node = NULL;
  SitTransform *transform = NULL;

  for (; replay != NULL; replay = replay->next)
    {
      switch (replay->node_type)
        {
        case SIT_TRANSFORM_NODE:
          {
            SitTransform *tmp;
            SitRenderNode *tmp_node;
            if (node)
              {
                tmp_node = sit_transform_node_new (node, replay->transform);
                sit_render_node_unref (node);
                node = tmp_node;
              }
            tmp = sit_transform_transform (sit_transform_ref (replay->transform), transform);
            sit_transform_unref (transform);
            transform = tmp;
          }
          break;

        case SIT_CONTAINER_NODE:
          if (node)
            {
              g_ptr_array_add (replay->container, node);
              node = sit_container_node_new ((SitRenderNode **) replay->container->pdata, replay->container->len);
              g_ptr_array_set_size (replay->container, replay->container->len - 1);
            }
          else
            {
              node = sit_container_node_new ((SitRenderNode **) replay->container->pdata, replay->container->len);
            }
          break;

        case SIT_CAIRO_NODE:
        case SIT_COLOR_NODE:
        case SIT_LINEAR_GRADIENT_NODE:
        case SIT_REPEATING_LINEAR_GRADIENT_NODE:
        case SIT_RADIAL_GRADIENT_NODE:
        case SIT_REPEATING_RADIAL_GRADIENT_NODE:
        case SIT_CONIC_GRADIENT_NODE:
        case SIT_BORDER_NODE:
        case SIT_TEXTURE_NODE:
        case SIT_INSET_SHADOW_NODE:
        case SIT_OUTSET_SHADOW_NODE:
        case SIT_COMPONENT_TRANSFER_NODE:
        case SIT_TEXT_NODE:
        case SIT_TEXTURE_SCALE_NODE:
        case SIT_OPACITY_NODE:
        case SIT_COLOR_MATRIX_NODE:
        case SIT_REPEAT_NODE:
        case SIT_SHADOW_NODE:
        case SIT_BLEND_NODE:
        case SIT_CROSS_FADE_NODE:
        case SIT_BLUR_NODE:
        case SIT_GL_SHADER_NODE:
        case SIT_MASK_NODE:
        case SIT_RENDER_DEBUG_NODE:
        case SIT_CLIP_NODE:
        case SIT_ROUNDED_CLIP_NODE:
        case SIT_FILL_NODE:
        case SIT_STROKE_NODE:
        case SIT_SUBSURFACE_NODE:
        case SIT_COPY_NODE:
        case SIT_PASTE_NODE:
        case SIT_COMPOSITE_NODE:
        case SIT_ISOLATION_NODE:
        case SIT_DISPLACEMENT_NODE:
        case SIT_ARITHMETIC_NODE:
          /* These all don't record anything, so we never
           * encounter them */
        case SIT_NOT_A_RENDER_NODE:
        default:
          g_assert_not_reached ();
        }
    }

  if (node && transform)
    {
      transform = sit_transform_invert (transform);
      if (transform)
        {
          SitRenderNode *tmp;

          if (node)
            {
              tmp = sit_transform_node_new (node, transform);
              sit_render_node_unref (node);
              node = tmp;
            }
        }
      else
        {
          g_warning ("Trying to paste non-invertible transform, ignoring.");
        }
    }
  g_clear_pointer (&transform, sit_transform_unref);
  if (node)
    {
      SitRenderNode *tmp = sit_isolation_node_new (node, SIT_ISOLATION_ALL);
      sit_render_node_unref (node);
      node = tmp;
    }

  return node;
}

static SitRenderNode *
replace_copy_paste_node_record (SitRenderReplay *replay,
                                SitRenderNode   *node,
                                gpointer         user_data)
{
  Recording *recording = user_data;
  SitRenderNode *result;

  switch (sit_render_node_get_node_type (node))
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
    case SIT_INSET_SHADOW_NODE:
    case SIT_OUTSET_SHADOW_NODE:
    case SIT_COMPONENT_TRANSFER_NODE:
    case SIT_CLIP_NODE:
    case SIT_ROUNDED_CLIP_NODE:
    case SIT_FILL_NODE:
    case SIT_STROKE_NODE:
    case SIT_TEXT_NODE:
    case SIT_RENDER_DEBUG_NODE:
    case SIT_TEXTURE_SCALE_NODE:
    case SIT_SUBSURFACE_NODE:
      /* keep recording */
      result = sit_render_replay_default (replay, node);
      break;

    case SIT_OPACITY_NODE:
    case SIT_COLOR_MATRIX_NODE:
    case SIT_REPEAT_NODE:
    case SIT_SHADOW_NODE:
    case SIT_BLEND_NODE:
    case SIT_CROSS_FADE_NODE:
    case SIT_BLUR_NODE:
    case SIT_GL_SHADER_NODE:
    case SIT_MASK_NODE:
    case SIT_COMPOSITE_NODE:
    case SIT_DISPLACEMENT_NODE:
    case SIT_ARITHMETIC_NODE:
      /* record a new background for each child */
      {
        const PartialNode *saved = recording->nodes;
        recording->nodes = NULL;
        result = sit_render_replay_default (replay, node);
        recording->nodes = saved;
      }
      break;

    case SIT_ISOLATION_NODE:
      /* Do either of the 2 above, depending on flags */
      {
        SitIsolation isolations = sit_isolation_node_get_isolations (node);
        Recording saved = *recording;
        if (isolations & SIT_ISOLATION_BACKGROUND)
          recording->nodes = NULL;
        if (isolations & SIT_ISOLATION_COPY_PASTE)
          recording->copies = NULL;
        result = sit_render_replay_default (replay, node);
        *recording = saved;
      }
      break;

    case SIT_TRANSFORM_NODE:
      /* store the transform so we can play it back later */
      {
        PartialNode partial = {
          .node_type = SIT_TRANSFORM_NODE,
          .transform = sit_transform_node_get_transform (node),
          .next = recording->nodes,
        };
        recording->nodes = &partial;
        result = sit_render_replay_default (replay, node);
        recording->nodes = partial.next;
      }
      break;

    case SIT_CONTAINER_NODE:
      /* replay things node by node to allow copy nodes inside */
      {
        PartialNode partial = {
          .node_type = SIT_CONTAINER_NODE,
          .container = g_ptr_array_new_with_free_func ((GDestroyNotify) sit_render_node_unref),
          .next = recording->nodes,
        };
        gboolean changed;
        guint i;

        recording->nodes = &partial;
        changed = FALSE;

        for (i = 0;
             i < sit_container_node_get_n_children (node);
             i++)
          {
            SitRenderNode *child = sit_container_node_get_child (node, i);
            SitRenderNode *replayed = sit_render_replay_filter_node (replay, child);

            if (replayed != child)
              changed = TRUE;

            if (replayed != NULL)
              g_ptr_array_add (partial.container, replayed);
          }

        if (!changed)
          result = sit_render_node_ref (node);
        else
          result = sit_container_node_new ((SitRenderNode **) partial.container->pdata,
                                           partial.container->len);

        g_ptr_array_unref (partial.container);
        recording->nodes = partial.next;
      }
      break;

    case SIT_COPY_NODE:
      /* keep recording on the current background, but also snapshot the
       * current state for replay */
      {
        Copy copy = {
          .nodes_copied = recording->nodes,
          .next_copy = recording->copies,
        };
        /* skip this node */
        recording->copies = &copy;
        result = sit_render_replay_filter_node (replay, sit_copy_node_get_child (node));
        recording->copies = copy.next_copy;
      }
      break;

    case SIT_PASTE_NODE:
      {
        const Copy *paste = recording->copies;
        gsize i;

        for (i = 0; i < sit_paste_node_get_depth (node); i++)
          {
            if (paste == NULL)
              break;

            paste = paste->next_copy;
          }
  
        if (paste)
          {
            SitRenderNode *child = replay_partial_node (paste->nodes_copied);
            if (child)
              {
                graphene_rect_t bounds;
                sit_render_node_get_bounds (node, &bounds);
                result = sit_clip_node_new (child, &bounds);
                sit_render_node_unref (child);
              }
            else
              result = sit_container_node_new (NULL, 0);
          }
        else
          result = sit_container_node_new (NULL, 0);
      }
      break;

    case SIT_NOT_A_RENDER_NODE:
    default:
      g_assert_not_reached ();
    }

  return result;
}

SitRenderNode *
sit_render_node_replace_copy_paste (SitRenderNode *node)
{
  Recording recording = { NULL, NULL };
  SitRenderReplay *replay;
  SitRenderNode *result;
  
  replay = sit_render_replay_new ();
  sit_render_replay_set_node_filter (replay,
                                     replace_copy_paste_node_record,
                                     &recording,
                                     NULL);
  result = sit_render_replay_filter_node (replay, node);
  sit_render_replay_free (replay);

  if (result == NULL)
    {
      graphene_rect_t bounds;
      sit_render_node_get_bounds (node, &bounds);
      result = sit_color_node_new (&(SitRGBA) { 0, 0, 0, 0 }, &bounds);
    }

  sit_render_node_unref (node);

  return result;
}

