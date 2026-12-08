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

#pragma once

#if !defined (__SIT_RENDER_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/render.h> can be included directly."
#endif

#include <sit/render/sitrendertypes.h>

G_BEGIN_DECLS

/**
 * SitRenderReplayNodeFilter:
 * @replay: The replay object used to replay the node
 * @node: The node to replay
 * @user_data: The user data
 *
 * A function to replay a node.
 *
 * The node may be returned unmodified.
 *
 * The node may be discarded by returning %NULL.
 *
 * If you do not want to do any handling yourself, call
 * [method@Sit.RenderReplay.default] to use the default handler
 * that calls your function on the children of the node.
 *
 * Returns: (transfer full) (nullable): The replayed node
 *
 * Since: 4.22
 */
typedef SitRenderNode * (* SitRenderReplayNodeFilter)           (SitRenderReplay                *replay,
                                                                 SitRenderNode                  *node,
                                                                 gpointer                        user_data);

/**
 * SitRenderReplayTextureFilter:
 * @replay: The replay object used to replay the node
 * @texture: The texture to filter
 * @user_data: The user data
 *
 * A function that filters textures.
 *
 * The function will be called by the default replay function for
 * all nodes with textures. They will then generate a node using the
 * returned texture.
 *
 * It is valid for the function to return the passed in texture if
 * the texture shuld not be modified.
 *
 * Returns: (transfer full): The filtered texture
 *
 * Since: 4.22
 */
typedef SitTexture *   (* SitRenderReplayTextureFilter)         (SitRenderReplay                *replay,
                                                                 SitTexture                     *texture,
                                                                 gpointer                        user_data);

/**
 * SitRenderReplayFontFilter:
 * @replay: The replay object used to replay the node
 * @font: The font to filter
 * @user_data: The user data
 *
 * A function that filters fonts.
 *
 * The function will be called by the default replay function for
 * all nodes with fonts. They will then generate a node using the
 * returned font.
 *
 * It is valid for the function to return the passed in font if
 * the font shuld not be modified.
 *
 * Returns: (transfer full): The filtered font
 *
 * Since: 4.22
 */
typedef PangoFont  *   (* SitRenderReplayFontFilter)            (SitRenderReplay                *replay,
                                                                 PangoFont                      *font,
                                                                 gpointer                        user_data);


SIT_AVAILABLE_IN_4_22
GType                   sit_render_replay_get_type              (void);
SIT_AVAILABLE_IN_4_22
SitRenderReplay *       sit_render_replay_new                   (void);
SIT_AVAILABLE_IN_4_22
void                    sit_render_replay_free                  (SitRenderReplay                *self);

SIT_AVAILABLE_IN_4_22
void                    sit_render_replay_set_node_filter       (SitRenderReplay                *self,
                                                                 SitRenderReplayNodeFilter       filter,
                                                                 gpointer                        user_data,
                                                                 GDestroyNotify                  user_destroy);
SIT_AVAILABLE_IN_4_22
SitRenderNode *         sit_render_replay_filter_node           (SitRenderReplay                *self,
                                                                 SitRenderNode                  *node);
SIT_AVAILABLE_IN_4_22
SitRenderNode *         sit_render_replay_default               (SitRenderReplay                *self,
                                                                 SitRenderNode                  *node);

SIT_AVAILABLE_IN_4_22
void                    sit_render_replay_set_texture_filter    (SitRenderReplay                *self,
                                                                 SitRenderReplayTextureFilter    filter,
                                                                 gpointer                        user_data,
                                                                 GDestroyNotify                  user_destroy);
SIT_AVAILABLE_IN_4_22
SitTexture *            sit_render_replay_filter_texture        (SitRenderReplay                *self,
                                                                 SitTexture                     *texture);
SIT_AVAILABLE_IN_4_22
void                    sit_render_replay_set_font_filter       (SitRenderReplay                *self,
                                                                 SitRenderReplayFontFilter       filter,
                                                                 gpointer                        user_data,
                                                                 GDestroyNotify                  user_destroy);
SIT_AVAILABLE_IN_4_22
PangoFont *             sit_render_replay_filter_font           (SitRenderReplay                *self,
                                                                 PangoFont                      *font);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitRenderReplay, sit_render_replay_free)

G_END_DECLS

