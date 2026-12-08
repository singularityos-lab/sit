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

#include "sitrenderreplay.h"

#include "sitrendernodeprivate.h"

/**
 * SitRenderReplay: (free-func sit_render_replay_free)
 *
 * A facility to replay a [class@Sit.RenderNode] and its children, potentially
 * modifying them.
 *
 * This is a utility tool to walk a rendernode tree. The most powerful way
 * is to provide a function via [method@Sit.RenderReplay.set_node_filter]
 * to filter each individual node and then run
 * [method@Sit.RenderReplay.filter_node] on the nodes you want to filter.
 *
 * If you want to just walk the node tree and extract information
 * without any modifications, you can also use [method@Sit.RenderNode.get_children].
 *
 * Here is a little example application that redacts text in a node file:
 *
 * ```
 * #include <sit/sit.h>
 *
 * static SitRenderNode *
 * redact_nodes (SitRenderReplay *replay,
 *               SitRenderNode   *node,
 *               gpointer         user_data)
 * {
 *   SitRenderNode *result;
 *
 *   if (sit_render_node_get_node_type (node) == SIT_TEXT_NODE)
 *     {
 *       graphene_rect_t bounds;
 *       const SitRGBA *color;
 *
 *       sit_render_node_get_bounds (node, &bounds);
 *       color = sit_text_node_get_color (node);
 *
 *       result = sit_color_node_new (color, &bounds);
 *     }
 *   else
 *     {
 *       result = sit_render_replay_default (replay, node);
 *     }
 *
 *   return result;
 * }
 *
 * int
 * main (int argc, char *argv[])
 * {
 *   GFile *file;
 *   GBytes *bytes;
 *   SitRenderNode *result, *node;
 *   SitRenderReplay *replay;
 *
 *   sit_init ();
 *
 *   if (argc != 3)
 *     {
 *       g_print ("usage: %s INFILE OUTFILE\n", argv[0]);
 *       return 0;
 *     }
 *
 *   file = g_file_new_for_commandline_arg (argv[1]);
 *   bytes = g_file_load_bytes (file, NULL, NULL, NULL);
 *   g_object_unref (file);
 *   if (bytes == NULL)
 *     return 1;
 *
 *   node = sit_render_node_deserialize (bytes, NULL, NULL);
 *   g_bytes_unref (bytes);
 *   if (node == NULL)
 *     return 1;
 *
 *   replay = sit_render_replay_new ();
 *   sit_render_replay_set_node_filter (replay, redact_nodes, NULL, NULL);
 *   result = sit_render_replay_filter_node (replay, node);
 *   sit_render_replay_free (replay);
 *
 *   if (!sit_render_node_write_to_file (result, argv[2], NULL))
 *     return 1;
 *
 *   sit_render_node_unref (result);
 *   sit_render_node_unref (node);
 *
 *   return 0;
 * }
 * ```
 *
 * Since: 4.22
 */

struct _SitRenderReplay
{
  SitRenderReplayNodeFilter node_filter;
  gpointer node_filter_data;
  GDestroyNotify node_filter_destroy;

  SitRenderReplayTextureFilter texture_filter;
  gpointer texture_filter_data;
  GDestroyNotify texture_filter_destroy;

  SitRenderReplayFontFilter font_filter;
  gpointer font_filter_data;
  GDestroyNotify font_filter_destroy;
};

/**
 * sit_render_replay_new:
 *
 * Creates a new replay object to replay nodes.
 *
 * Returns: A new replay object to replay nodes
 *
 * Since: 4.22
 **/
SitRenderReplay *
sit_render_replay_new (void)
{
  SitRenderReplay *self;

  self = g_new0 (SitRenderReplay, 1);

  return self;
}

/**
 * sit_render_replay_free:
 * @self: the replay object to free
 *
 * Frees a `SitRenderReplay`.
 *
 * Since: 4.22
 **/
void
sit_render_replay_free (SitRenderReplay *self)
{
  g_return_if_fail (self != NULL);

  sit_render_replay_set_node_filter (self, NULL, NULL, NULL);
  sit_render_replay_set_texture_filter (self, NULL, NULL, NULL);
  sit_render_replay_set_font_filter (self, NULL, NULL, NULL);

  g_free (self);
}

/**
 * sit_render_replay_set_node_filter:
 * @filter: (nullable) (scope notified) (closure user_data) (destroy user_destroy):
 *   the function to call to replay nodes
 * @user_data: user data to pass to @func
 * @user_destroy: destroy notify that will be called to release
 *   the user data parameter
 *
 * Sets the function to use as a node filter.
 *
 * This is the most complex function to use for replaying nodes.
 * It can either:
 *
 * * keep the node and just return it unchanged
 *
 * * create a replacement node and return that
 *
 * * discard the node by returning `NULL`
 *
 * * call [method@Sit.RenderReplay.default] to have the default handler
 *   run for this node, which calls your function on its children
 *
 * Since: 4.22
 */
void
sit_render_replay_set_node_filter (SitRenderReplay           *self,
                                   SitRenderReplayNodeFilter  filter,
                                   gpointer                   user_data,
                                   GDestroyNotify             user_destroy)
{
  g_return_if_fail (self != NULL);
  g_return_if_fail (filter || user_data == NULL);
  g_return_if_fail (user_data || !user_destroy);

  if (self->node_filter_destroy)
    self->node_filter_destroy (self->node_filter_data);

  self->node_filter = filter;
  self->node_filter_data = user_data;
  self->node_filter_destroy = user_destroy;
}

/**
 * sit_render_replay_filter_node:
 * @self: the replay
 * @node: the node to replay
 *
 * Replays a node using the replay's filter function.
 *
 * After the replay the node may be unchanged, or it may be
 * removed, which will result in %NULL being returned.
 *
 * If no filter node is set, [method@Sit.RenderReplay.default] is
 * called instead.
 *
 * Returns: (transfer full) (nullable): The replayed node
 *
 * Since: 4.22
 **/
SitRenderNode *
sit_render_replay_filter_node (SitRenderReplay *self,
                               SitRenderNode   *node)
{
  g_return_val_if_fail (self != NULL, NULL);
  g_return_val_if_fail (SIT_IS_RENDER_NODE (node), NULL);

  if (self->node_filter)
    return self->node_filter (self, node, self->node_filter_data);
  else
    return sit_render_replay_default (self, node);
}

/**
 * sit_render_replay_default:
 * @self: the replay
 * @node: the node to replay
 *
 * Replays the node using the default method.
 *
 * The default method calls [method@Sit.RenderReplay.filter_node]
 * on all its child nodes and the filter functions for all its
 * properties. If none of them are changed, it returns the passed
 * in node. Otherwise it constructs a new node with the changed
 * children and properties.
 *
 * It may not be possible to construct a new node when any of the
 * callbacks return NULL. In that case, this function will return
 * NULL, too.
 *
 * Returns: (transfer full) (nullable): The replayed node 
 *
 * Since: 4.22
 **/
SitRenderNode *
sit_render_replay_default (SitRenderReplay *self,
                           SitRenderNode   *node)
{
  g_return_val_if_fail (self != NULL, NULL);
  g_return_val_if_fail (SIT_IS_RENDER_NODE (node), NULL);

  return SIT_RENDER_NODE_GET_CLASS (node)->replay (node, self);
}

/**
 * sit_render_replay_set_texture_filter:
 * @self: the replay
 * @filter: (nullable) (scope notified) (closure user_data) (destroy user_destroy):
 *   the texture filter function
 * @user_data: user data to pass to @filter
 * @user_destroy: destroy notify that will be called to release
 *   the user data parameter
 *
 * Sets a filter function to be called by [method@Sit.RenderReplay.default]
 * for nodes that contain textures.
 *
 * You can call [method@SitRenderReplay.filter_texture] to filter
 * a texture yourself.
 *
 * Since: 4.22
 **/
void
sit_render_replay_set_texture_filter (SitRenderReplay              *self,
                                      SitRenderReplayTextureFilter  filter,
                                      gpointer                      user_data,
                                      GDestroyNotify                user_destroy)
{
  g_return_if_fail (self != NULL);
  g_return_if_fail (filter || user_data == NULL);
  g_return_if_fail (user_data || !user_destroy);

  if (self->texture_filter_destroy)
    self->texture_filter_destroy (self->texture_filter_data);

  if (filter)
    self->texture_filter = filter;
  self->texture_filter_data = user_data;
  self->texture_filter_destroy = user_destroy;
}

/**
 * sit_render_replay_filter_texture:
 * @self: the replay
 * @texture: The texture to filter
 *
 * Filters a texture using the current filter function.
 *
 * Returns: (transfer full): the filtered texture
 *
 * Since: 4.22
 **/
SitTexture *
sit_render_replay_filter_texture (SitRenderReplay *self,
                                  SitTexture      *texture)
{
  SitTexture *result;

  g_return_val_if_fail (self != NULL, NULL);
  g_return_val_if_fail (SIT_IS_TEXTURE (texture), NULL);

  if (!self->texture_filter)
    return g_object_ref (texture);

  result = self->texture_filter (self, texture, self->texture_filter_data);
  g_assert (result != NULL);

  return result;
}

/**
 * sit_render_replay_set_font_filter:
 * @self: the replay
 * @filter: (nullable) (scope notified) (closure user_data) (destroy user_destroy):
 *   the font filter function
 * @user_data: user data to pass to @filter
 * @user_destroy: destroy notify that will be called to release
 *   the user data parameter
 *
 * Sets a filter function to be called by [method@Sit.RenderReplay.default]
 * for nodes that contain fonts.
 *
 * You can call [method@SitRenderReplay.filter_font] to filter
 * a font yourself.
 *
 * Since: 4.22
 **/
void
sit_render_replay_set_font_filter (SitRenderReplay           *self,
                                   SitRenderReplayFontFilter  filter,
                                   gpointer                   user_data,
                                   GDestroyNotify             user_destroy)
{
  g_return_if_fail (self != NULL);
  g_return_if_fail (filter || user_data == NULL);
  g_return_if_fail (user_data || !user_destroy);

  if (self->font_filter_destroy)
    self->font_filter_destroy (self->font_filter_data);

  if (filter)
    self->font_filter = filter;
  self->font_filter_data = user_data;
  self->font_filter_destroy = user_destroy;
}

/**
 * sit_render_replay_filter_font:
 * @self: the replay
 * @font: The font to filter
 *
 * Filters a font using the current filter function.
 *
 * Returns: (transfer full): the filtered font
 *
 * Since: 4.22
 **/
PangoFont *
sit_render_replay_filter_font (SitRenderReplay *self,
                               PangoFont       *font)
{
  PangoFont *result;

  g_return_val_if_fail (self != NULL, NULL);
  g_return_val_if_fail (PANGO_IS_FONT (font), NULL);

  if (!self->font_filter)
    return g_object_ref (font);

  result = self->font_filter (self, font, self->font_filter_data);
  g_assert (result != NULL);

  return result;
}

G_DEFINE_POINTER_TYPE (SitRenderReplay, sit_render_replay)
