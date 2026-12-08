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

#include "sitglshadernode.h"

#include "sitcontainernodeprivate.h"
#include "sitrectprivate.h"
#include "sitrendernodeprivate.h"
#include "sitrenderreplay.h"

#include <sit/display/sitcairoprivate.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

/**
 * SitGLShaderNode:
 *
 * A render node using a GL shader when drawing its children nodes.
 */
struct _SitGLShaderNode
{
  SitRenderNode render_node;

  SitGLShader *shader;
  GBytes *args;
  SitRenderNode **children;
  guint n_children;
};

static void
sit_gl_shader_node_finalize (SitRenderNode *node)
{
  SitGLShaderNode *self = (SitGLShaderNode *) node;
  SitRenderNodeClass *parent_class = g_type_class_peek (g_type_parent (SIT_TYPE_GL_SHADER_NODE));

  for (guint i = 0; i < self->n_children; i++)
    sit_render_node_unref (self->children[i]);
  g_free (self->children);

  g_bytes_unref (self->args);

  g_object_unref (self->shader);

  parent_class->finalize (node);
}

static void
sit_gl_shader_node_draw (SitRenderNode *node,
                         cairo_t       *cr,
                         SitCairoData  *data)
{
  SitRGBA pink = { 255 / 255., 105 / 255., 180 / 255., 1.0 };

  sit_cairo_set_source_rgba_ccs (cr, data->ccs, &pink);
  sit_cairo_rect (cr, &node->bounds);
  cairo_fill (cr);
}

static void
sit_gl_shader_node_diff (SitRenderNode *node1,
                         SitRenderNode *node2,
                         SitDiffData   *data)
{
  SitGLShaderNode *self1 = (SitGLShaderNode *) node1;
  SitGLShaderNode *self2 = (SitGLShaderNode *) node2;

  if (sit_rect_equal (&node1->bounds, &node2->bounds) &&
      self1->shader == self2->shader &&
      g_bytes_compare (self1->args, self2->args) == 0 &&
      self1->n_children == self2->n_children)
    {
      cairo_region_t *child_region = cairo_region_create();
      for (guint i = 0; i < self1->n_children; i++)
        sit_render_node_diff (self1->children[i], self2->children[i], &(SitDiffData) { child_region, data->copies, data->surface });
      if (!cairo_region_is_empty (child_region))
        sit_render_node_diff_impossible (node1, node2, data);
      cairo_region_destroy (child_region);
    }
  else
    {
      sit_render_node_diff_impossible (node1, node2, data);
    }
}

static SitRenderNode **
sit_gl_shader_node_get_children (SitRenderNode *node,
                                 gsize         *n_children)
{
  SitGLShaderNode *self = (SitGLShaderNode *) node;

  *n_children = self->n_children;

  return self->children;
}

static SitRenderNode *
sit_gl_shader_node_replay (SitRenderNode   *node,
                           SitRenderReplay *replay)
{
  SitGLShaderNode *self = (SitGLShaderNode *) node;
  SitRenderNode *result;
  SitRenderNode **children;
  gboolean changed, all_empty;
  guint i;

  children = g_new (SitRenderNode *, self->n_children);
  changed = FALSE;
  all_empty = TRUE;

  for (i = 0; i < self->n_children; i++)
    {
      children[i] = sit_render_replay_filter_node (replay, self->children[i]);

      if (children[i] == NULL)
        children[i] = sit_container_node_new (NULL, 0);
      else
        all_empty = FALSE;

      if (children[i] != self->children[i])
        changed = TRUE;
    }

  if (!changed)
    result = sit_render_node_ref (node);
  else if (all_empty)
    result = NULL;
  else
    result = sit_gl_shader_node_new (self->shader,
                                     &node->bounds,
                                     self->args,
                                     children,
                                     self->n_children);

  for (i = 0; i < self->n_children; i++)
    sit_render_node_unref (children[i]);
  g_free (children);

  return result;
}

static void
sit_gl_shader_node_class_init (gpointer g_class,
                               gpointer class_data)
{
  SitRenderNodeClass *node_class = g_class;

  node_class->node_type = SIT_GL_SHADER_NODE;

  node_class->finalize = sit_gl_shader_node_finalize;
  node_class->draw = sit_gl_shader_node_draw;
  node_class->diff = sit_gl_shader_node_diff;
  node_class->get_children = sit_gl_shader_node_get_children;
  node_class->replay = sit_gl_shader_node_replay;
}

SIT_DEFINE_RENDER_NODE_TYPE (SitGLShaderNode, sit_gl_shader_node)

/**
 * sit_gl_shader_node_new:
 * @shader: the `SitGLShader`
 * @bounds: the rectangle to render the shader into
 * @args: Arguments for the uniforms
 * @children: (nullable) (array length=n_children): array of child nodes,
 *   these will be rendered to textures and used as input.
 * @n_children: Length of @children (currently the GL backend supports
 *   up to 4 children)
 *
 * Creates a `SitRenderNode` that will render the given @shader into the
 * area given by @bounds.
 *
 * The @args is a block of data to use for uniform input, as per types and
 * offsets defined by the @shader. Normally this is generated by
 * [method@Sit.GLShader.format_args] or [struct@Sit.ShaderArgsBuilder].
 *
 * See [class@Sit.GLShader] for details about how the shader should be written.
 *
 * All the children will be rendered into textures (if they aren't already
 * `SitTextureNodes`, which will be used directly). These textures will be
 * sent as input to the shader.
 *
 * If the renderer doesn't support GL shaders, or if there is any problem
 * when compiling the shader, then the node will draw pink. You should use
 * [method@Sit.GLShader.compile] to ensure the @shader will work for the
 * renderer before using it.
 *
 * Returns: (transfer full) (type SitGLShaderNode): A new `SitRenderNode`
 *
 * Deprecated: 4.16: SIT's new Vulkan-focused rendering
 *   does not support this feature. Use [SitGLArea](../sit/class.GLArea.html)
 *   for OpenGL rendering.
 */
SitRenderNode *
sit_gl_shader_node_new (SitGLShader           *shader,
                        const graphene_rect_t *bounds,
                        GBytes                *args,
                        SitRenderNode        **children,
                        guint                  n_children)
{
  SitGLShaderNode *self;
  SitRenderNode *node;

  g_return_val_if_fail (SIT_IS_GL_SHADER (shader), NULL);
  g_return_val_if_fail (bounds != NULL, NULL);
  g_return_val_if_fail (args != NULL, NULL);
  g_return_val_if_fail (g_bytes_get_size (args) == sit_gl_shader_get_args_size (shader), NULL);
  g_return_val_if_fail ((children == NULL && n_children == 0) ||
                        (n_children == sit_gl_shader_get_n_textures (shader)), NULL);

  self = sit_render_node_alloc (SIT_TYPE_GL_SHADER_NODE);
  node = (SitRenderNode *) self;
  node->preferred_depth = sit_color_state_get_depth (SIT_COLOR_STATE_SRGB);

  sit_rect_init_from_rect (&node->bounds, bounds);
  sit_rect_normalize (&node->bounds);

  self->shader = g_object_ref (shader);

  self->args = g_bytes_ref (args);

  self->n_children = n_children;
  if (n_children > 0)
    {
      self->children = g_malloc_n (n_children, sizeof (SitRenderNode *));
      for (guint i = 0; i < n_children; i++)
        {
          self->children[i] = sit_render_node_ref (children[i]);
          node->preferred_depth = sit_memory_depth_merge (node->preferred_depth,
                                                          sit_render_node_get_preferred_depth (children[i]));
          node->contains_subsurface_node |= sit_render_node_contains_subsurface_node (children[i]);
          node->contains_paste_node |= sit_render_node_contains_paste_node (children[i]);
        }
    }

  return node;
}

/**
 * sit_gl_shader_node_get_n_children:
 * @node: (type SitGLShaderNode): a `SitRenderNode` for a gl shader
 *
 * Returns the number of children
 *
 * Returns: The number of children
 *
 * Deprecated: 4.16: SIT's new Vulkan-focused rendering
 *   does not support this feature. Use [SitGLArea](../sit/class.GLArea.html)
 *   for OpenGL rendering.
 */
guint
sit_gl_shader_node_get_n_children (const SitRenderNode *node)
{
  const SitGLShaderNode *self = (const SitGLShaderNode *) node;

  return self->n_children;
}

/**
 * sit_gl_shader_node_get_child:
 * @node: (type SitGLShaderNode): a `SitRenderNode` for a gl shader
 * @idx: the position of the child to get
 *
 * Gets one of the children.
 *
 * Returns: (transfer none): the @idx'th child of @node
 *
 * Deprecated: 4.16: SIT's new Vulkan-focused rendering
 *   does not support this feature. Use [SitGLArea](../sit/class.GLArea.html)
 *   for OpenGL rendering.
 */
SitRenderNode *
sit_gl_shader_node_get_child (const SitRenderNode *node,
                              guint                idx)
{
  const SitGLShaderNode *self = (const SitGLShaderNode *) node;

  return self->children[idx];
}

/**
 * sit_gl_shader_node_get_shader:
 * @node: (type SitGLShaderNode): a `SitRenderNode` for a gl shader
 *
 * Gets shader code for the node.
 *
 * Returns: (transfer none): the `SitGLShader` shader
 */
SitGLShader *
sit_gl_shader_node_get_shader (const SitRenderNode *node)
{
  const SitGLShaderNode *self = (const SitGLShaderNode *) node;

  return self->shader;
}

/**
 * sit_gl_shader_node_get_args:
 * @node: (type SitGLShaderNode): a `SitRenderNode` for a gl shader
 *
 * Gets args for the node.
 *
 * Returns: (transfer none): A `GBytes` with the uniform arguments
 *
 * Deprecated: 4.16: SIT's new Vulkan-focused rendering
 *   does not support this feature. Use [SitGLArea](../sit/class.GLArea.html)
 *   for OpenGL rendering.
 */
GBytes *
sit_gl_shader_node_get_args (const SitRenderNode *node)
{
  const SitGLShaderNode *self = (const SitGLShaderNode *) node;

  return self->args;
}
G_GNUC_END_IGNORE_DEPRECATIONS
