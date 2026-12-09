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

#pragma once

#if !defined (__SIT_RENDER_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/render.h> can be included directly."
#endif

#include <sit/render/sitroundedrect.h>
#include <sit/render/sitrendertypes.h>
#include <sit/css/sitcss.h>

G_BEGIN_DECLS

#define SIT_TYPE_RENDER_NODE (sit_render_node_get_type ())

#define SIT_IS_RENDER_NODE(obj) (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_RENDER_NODE))

#define SIT_SERIALIZATION_ERROR       (sit_serialization_error_quark ())

typedef struct _SitColorStop            SitColorStop;

/**
 * SitColorStop:
 * @offset: the offset of the color stop
 * @color: the color at the given offset
 *
 * A color stop in a gradient node.
 */
struct _SitColorStop
{
  float offset;
  SitRGBA color;
};

typedef struct _SitParseLocation SitParseLocation;

/**
 * SitParseLocation:
 * @bytes: the offset of the location in the parse buffer, as bytes
 * @chars: the offset of the location in the parse buffer, as characters
 * @lines: the line of the location in the parse buffer
 * @line_bytes: the position in the line, as bytes
 * @line_chars: the position in the line, as characters
 *
 * A location in a parse buffer.
 */
struct _SitParseLocation
{
  gsize bytes;
  gsize chars;
  gsize lines;
  gsize line_bytes;
  gsize line_chars;
};

/**
 * SitParseErrorFunc:
 * @start: start of the error location
 * @end: end of the error location
 * @error: the error
 * @user_data: user data
 *
 * Type of callback that is called when an error occurs
 * during node deserialization.
 */
typedef void           (* SitParseErrorFunc)                    (const SitParseLocation *start,
                                                                 const SitParseLocation *end,
                                                                 const GError           *error,
                                                                 gpointer                user_data);

SIT_AVAILABLE_IN_ALL
GType                   sit_render_node_get_type                (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
GQuark                  sit_serialization_error_quark           (void);

SIT_AVAILABLE_IN_ALL
SitRenderNode *         sit_render_node_ref                     (SitRenderNode *node);
SIT_AVAILABLE_IN_ALL
void                    sit_render_node_unref                   (SitRenderNode *node);

SIT_AVAILABLE_IN_ALL
SitRenderNodeType       sit_render_node_get_node_type           (const SitRenderNode *node);

SIT_AVAILABLE_IN_ALL
void                    sit_render_node_get_bounds              (SitRenderNode   *node,
                                                                 graphene_rect_t *bounds);
SIT_AVAILABLE_IN_4_22
SitRenderNode **        sit_render_node_get_children            (SitRenderNode   *self,
                                                                 gsize           *n_children);

SIT_AVAILABLE_IN_4_16
gboolean                sit_render_node_get_opaque_rect         (SitRenderNode   *self,
                                                                 graphene_rect_t *out_opaque) G_GNUC_WARN_UNUSED_RESULT;

SIT_AVAILABLE_IN_ALL
void                    sit_render_node_draw                    (SitRenderNode *node,
                                                                 cairo_t       *cr);

SIT_AVAILABLE_IN_ALL
GBytes *                sit_render_node_serialize               (SitRenderNode *node);
SIT_AVAILABLE_IN_ALL
gboolean                sit_render_node_write_to_file           (SitRenderNode *node,
                                                                 const char    *filename,
                                                                 GError       **error);
SIT_AVAILABLE_IN_ALL
SitRenderNode *         sit_render_node_deserialize             (GBytes            *bytes,
                                                                 SitParseErrorFunc  error_func,
                                                                 gpointer           user_data);

/**
 * SIT_VALUE_HOLDS_RENDER_NODE:
 * @value: a `GValue`
 *
 * Evaluates to true if @value was initialized with `SIT_TYPE_RENDER_NODE`.
 */
#define SIT_VALUE_HOLDS_RENDER_NODE(value)       (G_VALUE_HOLDS ((value), SIT_TYPE_RENDER_NODE))

SIT_AVAILABLE_IN_4_4
void                    sit_value_set_render_node               (GValue                   *value,
                                                                 SitRenderNode            *node);
SIT_AVAILABLE_IN_4_4
void                    sit_value_take_render_node              (GValue                   *value,
                                                                 SitRenderNode            *node);
SIT_AVAILABLE_IN_4_4
SitRenderNode *         sit_value_get_render_node               (const GValue             *value);
SIT_AVAILABLE_IN_4_4
SitRenderNode *         sit_value_dup_render_node               (const GValue             *value);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitRenderNode, sit_render_node_unref)

G_END_DECLS
