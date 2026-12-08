/*
 * Copyright © 2023 Benjamin Otte
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Authors: Benjamin Otte <otte@gnome.org>
 */

#include "config.h"

#include "sitgltexturebuilder.h"

#include "sitdisplayenumtypes.h"
#include "sitglcontext.h"
#include "sitcolorstate.h"
#include "sitgltextureprivate.h"

#include <cairo-gobject.h>

struct _SitGLTextureBuilder
{
  GObject parent_instance;

  SitGLContext *context;
  guint id;
  int width;
  int height;
  SitMemoryFormat format;
  gboolean has_mipmap;
  gpointer sync;
  SitColorState *color_state;

  SitTexture *update_texture;
  cairo_region_t *update_region;
};

struct _SitGLTextureBuilderClass
{
  GObjectClass parent_class;
};

/**
 * SitGLTextureBuilder:
 *
 * Constructs [class@Sit.Texture] objects from GL textures.
 *
 * The operation is quite simple: Create a texture builder, set all the necessary
 * properties - keep in mind that the properties [property@Sit.GLTextureBuilder:context],
 * [property@Sit.GLTextureBuilder:id], [property@Sit.GLTextureBuilder:width], and 
 * [property@Sit.GLTextureBuilder:height] are mandatory - and then call
 * [method@Sit.GLTextureBuilder.build] to create the new texture.
 *
 * `SitGLTextureBuilder` can be used for quick one-shot construction of
 * textures as well as kept around and reused to construct multiple textures.
 *
 * Since: 4.12
 */

enum
{
  PROP_0,
  PROP_CONTEXT,
  PROP_FORMAT,
  PROP_HAS_MIPMAP,
  PROP_HEIGHT,
  PROP_ID,
  PROP_SYNC,
  PROP_COLOR_STATE,
  PROP_UPDATE_REGION,
  PROP_UPDATE_TEXTURE,
  PROP_WIDTH,

  N_PROPS
};

G_DEFINE_TYPE (SitGLTextureBuilder, sit_gl_texture_builder, G_TYPE_OBJECT)

static GParamSpec *properties[N_PROPS] = { NULL, };

static void
sit_gl_texture_builder_dispose (GObject *object)
{
  SitGLTextureBuilder *self = SIT_GL_TEXTURE_BUILDER (object);

  g_clear_object (&self->context);

  g_clear_object (&self->update_texture);
  g_clear_pointer (&self->update_region, cairo_region_destroy);
  g_clear_pointer (&self->color_state, sit_color_state_unref);

  G_OBJECT_CLASS (sit_gl_texture_builder_parent_class)->dispose (object);
}

static void
sit_gl_texture_builder_get_property (GObject    *object,
                                     guint       property_id,
                                     GValue     *value,
                                     GParamSpec *pspec)
{
  SitGLTextureBuilder *self = SIT_GL_TEXTURE_BUILDER (object);

  switch (property_id)
    {
    case PROP_CONTEXT:
      g_value_set_object (value, self->context);
      break;

    case PROP_FORMAT:
      g_value_set_enum (value, self->format);
      break;

    case PROP_HAS_MIPMAP:
      g_value_set_boolean (value, self->has_mipmap);
      break;

    case PROP_HEIGHT:
      g_value_set_int (value, self->height);
      break;

    case PROP_ID:
      g_value_set_uint (value, self->id);
      break;

    case PROP_SYNC:
      g_value_set_pointer (value, self->sync);
      break;

    case PROP_COLOR_STATE:
      g_value_set_boxed (value, self->color_state);
      break;

    case PROP_UPDATE_REGION:
      g_value_set_boxed (value, self->update_region);
      break;

    case PROP_UPDATE_TEXTURE:
      g_value_set_object (value, self->update_texture);
      break;

    case PROP_WIDTH:
      g_value_set_int (value, self->width);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
sit_gl_texture_builder_set_property (GObject      *object,
                                     guint         property_id,
                                     const GValue *value,
                                     GParamSpec   *pspec)
{
  SitGLTextureBuilder *self = SIT_GL_TEXTURE_BUILDER (object);

  switch (property_id)
    {
    case PROP_CONTEXT:
      sit_gl_texture_builder_set_context (self, g_value_get_object (value));
      break;

    case PROP_FORMAT:
      sit_gl_texture_builder_set_format (self, g_value_get_enum (value));
      break;

    case PROP_HAS_MIPMAP:
      sit_gl_texture_builder_set_has_mipmap (self, g_value_get_boolean (value));
      break;

    case PROP_HEIGHT:
      sit_gl_texture_builder_set_height (self, g_value_get_int (value));
      break;

    case PROP_ID:
      sit_gl_texture_builder_set_id (self, g_value_get_uint (value));
      break;

    case PROP_SYNC:
      sit_gl_texture_builder_set_sync (self, g_value_get_pointer (value));
      break;

    case PROP_COLOR_STATE:
      sit_gl_texture_builder_set_color_state (self, g_value_get_boxed (value));
      break;

    case PROP_UPDATE_REGION:
      sit_gl_texture_builder_set_update_region (self, g_value_get_boxed (value));
      break;

    case PROP_UPDATE_TEXTURE:
      sit_gl_texture_builder_set_update_texture (self, g_value_get_object (value));
      break;

    case PROP_WIDTH:
      sit_gl_texture_builder_set_width (self, g_value_get_int (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
sit_gl_texture_builder_class_init (SitGLTextureBuilderClass *klass)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);

  gobject_class->dispose = sit_gl_texture_builder_dispose;
  gobject_class->get_property = sit_gl_texture_builder_get_property;
  gobject_class->set_property = sit_gl_texture_builder_set_property;

  /**
   * SitGLTextureBuilder:context:
   *
   * The context owning the texture.
   *
   * Since: 4.12
   */
  properties[PROP_CONTEXT] =
    g_param_spec_object ("context", NULL, NULL,
                         SIT_TYPE_GL_CONTEXT,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * SitGLTextureBuilder:format:
   *
   * The format when downloading the texture.
   *
   * Since: 4.12
   */
  properties[PROP_FORMAT] =
    g_param_spec_enum ("format", NULL, NULL,
                       SIT_TYPE_MEMORY_FORMAT,
                       SIT_MEMORY_R8G8B8A8_PREMULTIPLIED,
                       G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * SitGLTextureBuilder:has-mipmap:
   *
   * If the texture has a mipmap.
   *
   * Since: 4.12
   */
  properties[PROP_HAS_MIPMAP] =
    g_param_spec_boolean ("has-mipmap", NULL, NULL,
                          FALSE,
                          G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * SitGLTextureBuilder:height:
   *
   * The height of the texture.
   *
   * Since: 4.12
   */
  properties[PROP_HEIGHT] =
    g_param_spec_int ("height", NULL, NULL,
                      G_MININT, G_MAXINT, 0,
                      G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * SitGLTextureBuilder:id:
   *
   * The texture ID to use.
   *
   * Since: 4.12
   */
  properties[PROP_ID] =
    g_param_spec_uint ("id", NULL, NULL,
                       0, G_MAXUINT, 0,
                       G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * SitGLTextureBuilder:sync:
   *
   * An optional `GLSync` object.
   *
   * If this is set, SIT will wait on it before using the texture.
   *
   * Since: 4.12
   */
  properties[PROP_SYNC] =
    g_param_spec_pointer ("sync", NULL, NULL,
                          G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * SitGLTextureBuilder:color-state:
   *
   * The color state of the texture.
   *
   * Since: 4.16
   */
  properties[PROP_COLOR_STATE] =
    g_param_spec_boxed ("color-state", NULL, NULL,
                        SIT_TYPE_COLOR_STATE,
                        G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * SitGLTextureBuilder:update-region:
   *
   * The update region for [property@Sit.GLTextureBuilder:update-texture].
   *
   * Since: 4.12
   */
  properties[PROP_UPDATE_REGION] =
    g_param_spec_boxed ("update-region", NULL, NULL,
                        CAIRO_GOBJECT_TYPE_REGION,
                        G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * SitGLTextureBuilder:update-texture:
   *
   * The texture [property@Sit.GLTextureBuilder:update-region] is an update for.
   *
   * Since: 4.12
   */
  properties[PROP_UPDATE_TEXTURE] =
    g_param_spec_object ("update-texture", NULL, NULL,
                         SIT_TYPE_TEXTURE,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * SitGLTextureBuilder:width:
   *
   * The width of the texture.
   *
   * Since: 4.12
   */
  properties[PROP_WIDTH] =
    g_param_spec_int ("width", NULL, NULL,
                      G_MININT, G_MAXINT, 0,
                      G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  g_object_class_install_properties (gobject_class, N_PROPS, properties);
}

static void
sit_gl_texture_builder_init (SitGLTextureBuilder *self)
{
  self->format = SIT_MEMORY_R8G8B8A8_PREMULTIPLIED;
  self->color_state = sit_color_state_ref (sit_color_state_get_srgb ());
}

/**
 * sit_gl_texture_builder_new: (constructor):
 *
 * Creates a new texture builder.
 *
 * Returns: the new `SitTextureBuilder`
 *
 * Since: 4.12
 **/
SitGLTextureBuilder *
sit_gl_texture_builder_new (void)
{
  return g_object_new (SIT_TYPE_GL_TEXTURE_BUILDER, NULL);
}

/**
 * sit_gl_texture_builder_get_context:
 * @self: a `SitGLTextureBuilder`
 *
 * Gets the context previously set via sit_gl_texture_builder_set_context() or
 * %NULL if none was set.
 *
 * Returns: (transfer none) (nullable): The context
 *
 * Since: 4.12
 */
SitGLContext *
sit_gl_texture_builder_get_context (SitGLTextureBuilder *self)
{
  g_return_val_if_fail (SIT_IS_GL_TEXTURE_BUILDER (self), NULL);

  return self->context;
}

/**
 * sit_gl_texture_builder_set_context:
 * @self: a `SitGLTextureBuilder`
 * @context: (nullable): The context the texture belongs to or %NULL to unset
 *
 * Sets the context to be used for the texture. This is the context that owns
 * the texture.
 *
 * The context must be set before calling [method@Sit.GLTextureBuilder.build].
 *
 * Since: 4.12
 */
void
sit_gl_texture_builder_set_context (SitGLTextureBuilder *self,
                                    SitGLContext        *context)
{
  g_return_if_fail (SIT_IS_GL_TEXTURE_BUILDER (self));
  g_return_if_fail (context == NULL || SIT_IS_GL_CONTEXT (context));

  if (!g_set_object (&self->context, context))
    return;

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_CONTEXT]);
}

/**
 * sit_gl_texture_builder_get_height:
 * @self: a `SitGLTextureBuilder`
 *
 * Gets the height previously set via sit_gl_texture_builder_set_height() or
 * 0 if the height wasn't set.
 *
 * Returns: The height
 *
 * Since: 4.12
 */
int
sit_gl_texture_builder_get_height (SitGLTextureBuilder *self)
{
  g_return_val_if_fail (SIT_IS_GL_TEXTURE_BUILDER (self), 0);

  return self->height;
}

/**
 * sit_gl_texture_builder_set_height:
 * @self: a `SitGLTextureBuilder`
 * @height: The texture's height or 0 to unset
 *
 * Sets the height of the texture.
 *
 * The height must be set before calling [method@Sit.GLTextureBuilder.build].
 *
 * Since: 4.12
 */
void
sit_gl_texture_builder_set_height (SitGLTextureBuilder *self,
                                   int                  height)
{
  g_return_if_fail (SIT_IS_GL_TEXTURE_BUILDER (self));

  if (self->height == height)
    return;

  self->height = height;

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_HEIGHT]);
}

/**
 * sit_gl_texture_builder_get_id:
 * @self: a `SitGLTextureBuilder`
 *
 * Gets the texture id previously set via sit_gl_texture_builder_set_id() or
 * 0 if the id wasn't set.
 *
 * Returns: The id
 *
 * Since: 4.12
 */
guint
sit_gl_texture_builder_get_id (SitGLTextureBuilder *self)
{
  g_return_val_if_fail (SIT_IS_GL_TEXTURE_BUILDER (self), 0);

  return self->id;
}

/**
 * sit_gl_texture_builder_set_id:
 * @self: a `SitGLTextureBuilder`
 * @id: The texture id to be used for creating the texture
 *
 * Sets the texture id of the texture. The texture id must remain unmodified
 * until the texture was finalized. See [method@Sit.GLTextureBuilder.build]
 * for a longer discussion.
 *
 * The id must be set before calling [method@Sit.GLTextureBuilder.build].
 *
 * Since: 4.12
 */
void
sit_gl_texture_builder_set_id (SitGLTextureBuilder *self,
                               guint                id)
{
  g_return_if_fail (SIT_IS_GL_TEXTURE_BUILDER (self));

  if (self->id == id)
    return;

  self->id = id;

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_ID]);
}

/**
 * sit_gl_texture_builder_get_width:
 * @self: a `SitGLTextureBuilder`
 *
 * Gets the width previously set via sit_gl_texture_builder_set_width() or
 * 0 if the width wasn't set.
 *
 * Returns: The width
 *
 * Since: 4.12
 */
int
sit_gl_texture_builder_get_width (SitGLTextureBuilder *self)
{
  g_return_val_if_fail (SIT_IS_GL_TEXTURE_BUILDER (self), 0);

  return self->width;
}

/**
 * sit_gl_texture_builder_set_width:
 * @self: a `SitGLTextureBuilder`
 * @width: The texture's width or 0 to unset
 *
 * Sets the width of the texture.
 *
 * The width must be set before calling [method@Sit.GLTextureBuilder.build].
 *
 * Since: 4.12
 */
void
sit_gl_texture_builder_set_width (SitGLTextureBuilder *self,
                                  int                  width)
{
  g_return_if_fail (SIT_IS_GL_TEXTURE_BUILDER (self));

  if (self->width == width)
    return;

  self->width = width;

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_WIDTH]);
}

/**
 * sit_gl_texture_builder_get_has_mipmap:
 * @self: a `SitGLTextureBuilder`
 *
 * Gets whether the texture has a mipmap.
 *
 * Returns: Whether the texture has a mipmap
 *
 * Since: 4.12
 */
gboolean
sit_gl_texture_builder_get_has_mipmap (SitGLTextureBuilder *self)
{
  g_return_val_if_fail (SIT_IS_GL_TEXTURE_BUILDER (self), FALSE);

  return self->has_mipmap;
}

/**
 * sit_gl_texture_builder_set_has_mipmap:
 * @self: a `SitGLTextureBuilder`
 * @has_mipmap: Whether the texture has a mipmap
 *
 * Sets whether the texture has a mipmap. This allows the renderer and other users of the
 * generated texture to use a higher quality downscaling.
 *
 * Typically, the `glGenerateMipmap` function is used to generate a mimap.
 *
 * Since: 4.12
 */
void
sit_gl_texture_builder_set_has_mipmap (SitGLTextureBuilder *self,
                                       gboolean             has_mipmap)
{
  g_return_if_fail (SIT_IS_GL_TEXTURE_BUILDER (self));

  if (self->has_mipmap == has_mipmap)
    return;

  self->has_mipmap = has_mipmap;

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_HAS_MIPMAP]);
}

/**
 * sit_gl_texture_builder_get_sync:
 * @self: a `SitGLTextureBuilder`
 *
 * Gets the `GLsync` previously set via sit_gl_texture_builder_set_sync().
 *
 * Returns: (nullable): the `GLSync`
 *
 * Since: 4.12
 */
gpointer
sit_gl_texture_builder_get_sync (SitGLTextureBuilder *self)
{
  g_return_val_if_fail (SIT_IS_GL_TEXTURE_BUILDER (self), NULL);

  return self->sync;
}

/**
 * sit_gl_texture_builder_set_sync:
 * @self: a `SitGLTextureBuilder`
 * @sync: (nullable): the GLSync object
 *
 * Sets the GLSync object to use for the texture.
 *
 * SIT will wait on this object before using the created `SitTexture`.
 *
 * The `destroy` function that is passed to [method@Sit.GLTextureBuilder.build]
 * is responsible for freeing the sync object when it is no longer needed.
 * The texture builder does not destroy it and it is the callers
 * responsibility to make sure it doesn't leak.
 *
 * Since: 4.12
 */
void
sit_gl_texture_builder_set_sync (SitGLTextureBuilder *self,
                                 gpointer             sync)
{
  g_return_if_fail (SIT_IS_GL_TEXTURE_BUILDER (self));

  if (self->sync == sync)
    return;

  self->sync = sync;

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_SYNC]);
}

/**
 * sit_gl_texture_builder_get_color_state:
 * @self: a `SitGLTextureBuilder`
 *
 * Gets the color state previously set via sit_gl_texture_builder_set_color_state().
 *
 * Returns: (transfer none): the color state
 *
 * Since: 4.16
 */
SitColorState *
sit_gl_texture_builder_get_color_state (SitGLTextureBuilder *self)
{
  g_return_val_if_fail (SIT_IS_GL_TEXTURE_BUILDER (self), NULL);

  return self->color_state;
}

/**
 * sit_gl_texture_builder_set_color_state:
 * @self: a `SitGLTextureBuilder`
 * @color_state: a `SitColorState`
 *
 * Sets the color state for the texture.
 *
 * By default, the sRGB colorstate is used. If you don't know what
 * colorstates are, this is probably the right thing.
 *
 * Since: 4.16
 */
void
sit_gl_texture_builder_set_color_state (SitGLTextureBuilder *self,
                                        SitColorState       *color_state)
{
  g_return_if_fail (SIT_IS_GL_TEXTURE_BUILDER (self));
  g_return_if_fail (color_state != NULL);

  if (sit_color_state_equal (self->color_state, color_state))
    return;

  g_clear_pointer (&self->color_state, sit_color_state_unref);
  self->color_state = sit_color_state_ref (color_state);
  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_COLOR_STATE]);
}

/**
 * sit_gl_texture_builder_get_format:
 * @self: a `SitGLTextureBuilder`
 *
 * Gets the format previously set via sit_gl_texture_builder_set_format().
 *
 * Returns: The format
 *
 * Since: 4.12
 */
SitMemoryFormat
sit_gl_texture_builder_get_format (SitGLTextureBuilder *self)
{
  g_return_val_if_fail (SIT_IS_GL_TEXTURE_BUILDER (self), SIT_MEMORY_R8G8B8A8_PREMULTIPLIED);

  return self->format;
}

/**
 * sit_gl_texture_builder_set_format:
 * @self: a `SitGLTextureBuilder`
 * @format: The texture's format
 *
 * Sets the format of the texture. The default is `SIT_MEMORY_R8G8B8A8_PREMULTIPLIED`.
 *
 * The format is the preferred format the texture data should be downloaded to. The
 * format must be supported by the GL version of [property@Sit.GLTextureBuilder:context].
 *
 * SIT's texture download code assumes that the format corresponds to the storage
 * parameters of the GL texture in an obvious way. For example, a format of
 * `SIT_MEMORY_R16G16B16A16_PREMULTIPLIED` is expected to be stored as `GL_RGBA16`
 * texture, and `SIT_MEMORY_G8A8` is expected to be stored as `GL_RG8` texture.
 *
 * Setting the right format is particularly useful when using high bit depth textures
 * to preserve the bit depth, to set the correct value for unpremultiplied textures
 * and to make sure opaque textures are treated as such.
 *
 * Non-RGBA textures need to have swizzling parameters set up properly to be usable
 * in SIT's shaders.
 *
 * Since: 4.12
 */
void
sit_gl_texture_builder_set_format (SitGLTextureBuilder *self,
                                   SitMemoryFormat      format)
{
  g_return_if_fail (SIT_IS_GL_TEXTURE_BUILDER (self));

  if (self->format == format)
    return;

  self->format = format;

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_FORMAT]);
}

/**
 * sit_gl_texture_builder_get_update_texture:
 * @self: a `SitGLTextureBuilder`
 *
 * Gets the texture previously set via sit_gl_texture_builder_set_update_texture() or
 * %NULL if none was set.
 *
 * Returns: (transfer none) (nullable): The texture 
 *
 * Since: 4.12
 */
SitTexture *
sit_gl_texture_builder_get_update_texture (SitGLTextureBuilder *self)
{
  g_return_val_if_fail (SIT_IS_GL_TEXTURE_BUILDER (self), NULL);

  return self->update_texture;
}

/**
 * sit_gl_texture_builder_set_update_texture:
 * @self: a `SitGLTextureBuilder`
 * @texture: (nullable): the texture to update
 *
 * Sets the texture to be updated by this texture. See
 * [method@Sit.GLTextureBuilder.set_update_region] for an explanation.
 *
 * Since: 4.12
 */
void
sit_gl_texture_builder_set_update_texture (SitGLTextureBuilder *self,
                                           SitTexture          *texture)
{
  g_return_if_fail (SIT_IS_GL_TEXTURE_BUILDER (self));
  g_return_if_fail (texture == NULL || SIT_IS_TEXTURE (texture));

  if (!g_set_object (&self->update_texture, texture))
    return;

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_UPDATE_TEXTURE]);
}

/**
 * sit_gl_texture_builder_get_update_region:
 * @self: a `SitGLTextureBuilder`
 *
 * Gets the region previously set via sit_gl_texture_builder_set_update_region() or
 * %NULL if none was set.
 *
 * Returns: (transfer none) (nullable): The region 
 *
 * Since: 4.12
 */
cairo_region_t *
sit_gl_texture_builder_get_update_region (SitGLTextureBuilder *self)
{
  g_return_val_if_fail (SIT_IS_GL_TEXTURE_BUILDER (self), NULL);

  return self->update_region;
}

/**
 * sit_gl_texture_builder_set_update_region:
 * @self: a `SitGLTextureBuilder`
 * @region: (nullable): the region to update
 *
 * Sets the region to be updated by this texture. Together with
 * [property@Sit.GLTextureBuilder:update-texture] this describes an
 * update of a previous texture.
 *
 * When rendering animations of large textures, it is possible that
 * consecutive textures are only updating contents in parts of the texture.
 * It is then possible to describe this update via these two properties,
 * so that SIT can avoid rerendering parts that did not change.
 *
 * An example would be a screen recording where only the mouse pointer moves.
 *
 * Since: 4.12
 */
void
sit_gl_texture_builder_set_update_region (SitGLTextureBuilder *self,
                                         cairo_region_t      *region)
{
  g_return_if_fail (SIT_IS_GL_TEXTURE_BUILDER (self));

  if (self->update_region == region)
    return;

  g_clear_pointer (&self->update_region, cairo_region_destroy);

  if (region)
    self->update_region = cairo_region_reference (region);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_UPDATE_REGION]);
}

/**
 * sit_gl_texture_builder_build:
 * @self: a `SitGLTextureBuilder`
 * @destroy: (nullable): destroy function to be called when the texture is
 *   released
 * @data: user data to pass to the destroy function
 *
 * Builds a new `SitTexture` with the values set up in the builder.
 *
 * The `destroy` function gets called when the returned texture gets released;
 * either when the texture is finalized or by an explicit call to
 * [method@Sit.GLTexture.release]. It should release all GL resources associated
 * with the texture, such as the [property@Sit.GLTextureBuilder:id] and the
 * [property@Sit.GLTextureBuilder:sync].
 *
 * Note that it is a programming error to call this function if any mandatory
 * property has not been set.
 *
 * It is possible to call this function multiple times to create multiple textures,
 * possibly with changing properties in between.
 *
 * Returns: (transfer full): a newly built `SitTexture`
 *
 * Since: 4.12
 */
SitTexture *
sit_gl_texture_builder_build (SitGLTextureBuilder *self,
                              GDestroyNotify       destroy,
                              gpointer             data)
{
  g_return_val_if_fail (SIT_IS_GL_TEXTURE_BUILDER (self), NULL);
  g_return_val_if_fail (destroy == NULL || data != NULL, NULL);
  g_return_val_if_fail (self->context != NULL, NULL);
  g_return_val_if_fail (self->id != 0, NULL);
  g_return_val_if_fail (self->width > 0, NULL);
  g_return_val_if_fail (self->height > 0, NULL);

  return sit_gl_texture_new_from_builder (self, destroy, data);
}

