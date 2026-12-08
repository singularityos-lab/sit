/*
 * Copyright © 2018 Benjamin Otte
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

#include "sitmemorytextureprivate.h"

#include "sitcolorstateprivate.h"
#include "sitmemoryformatprivate.h"

/**
 * SitMemoryTexture:
 *
 * A `SitTexture` representing image data in memory.
 */

struct _SitMemoryTexture
{
  SitTexture parent_instance;

  GBytes *bytes;
  SitMemoryLayout layout;
};

struct _SitMemoryTextureClass
{
  SitTextureClass parent_class;
};

G_DEFINE_TYPE (SitMemoryTexture, sit_memory_texture, SIT_TYPE_TEXTURE)

static void
sit_memory_texture_dispose (GObject *object)
{
  SitMemoryTexture *self = SIT_MEMORY_TEXTURE (object);

  g_clear_pointer (&self->bytes, g_bytes_unref);

  G_OBJECT_CLASS (sit_memory_texture_parent_class)->dispose (object);
}

static void
sit_memory_texture_download (SitTexture            *texture,
                             guchar                *data,
                             const SitMemoryLayout *layout,
                             SitColorState         *color_state)
{
  SitMemoryTexture *self = SIT_MEMORY_TEXTURE (texture);

  sit_memory_convert (data,
                      layout,
                      color_state,
                      (guchar *) g_bytes_get_data (self->bytes, NULL),
                      &self->layout,
                      texture->color_state);
}

static void
sit_memory_texture_class_init (SitMemoryTextureClass *klass)
{
  SitTextureClass *texture_class = SIT_TEXTURE_CLASS (klass);
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);

  texture_class->download = sit_memory_texture_download;

  gobject_class->dispose = sit_memory_texture_dispose;
}

static void
sit_memory_texture_init (SitMemoryTexture *self)
{
}

static GBytes *
sit_memory_sanitize (GBytes                *bytes,
                     const SitMemoryLayout *layout,
                     SitMemoryLayout       *out_layout)
{
  gsize align;
  const guchar *data;
  guchar *copy;

  data = g_bytes_get_data (bytes, NULL);
  align = sit_memory_format_alignment (layout->format);

  if (GPOINTER_TO_SIZE (data) % align == 0 &&
      sit_memory_layout_is_aligned (layout, align))
    {
      *out_layout = *layout;
      return bytes;
    }

  sit_memory_layout_init (out_layout,
                          layout->format,
                          layout->width,
                          layout->height,
                          align);
  
  copy = g_malloc (out_layout->size);
  sit_memory_copy (copy, out_layout, data, layout);

  g_bytes_unref (bytes);

  return g_bytes_new_take (copy, out_layout->size);
}

SitTexture *
sit_memory_texture_new_from_layout (GBytes                *bytes,
                                    const SitMemoryLayout *layout,
                                    SitColorState         *color_state,
                                    SitTexture            *update_texture,
                                    const cairo_region_t  *update_region)
{
  SitMemoryTexture *self;
  SitTexture *texture;

  self = g_object_new (SIT_TYPE_MEMORY_TEXTURE,
                       "width", layout->width,
                       "height", layout->height,
                       "color-state", color_state,
                       NULL);
  texture = SIT_TEXTURE (self);

  texture->format = layout->format,
  self->bytes = sit_memory_sanitize (g_bytes_ref (bytes),
                                     layout,
                                     &self->layout);
  
  if (update_texture)
    {
      if (update_region)
        {
          cairo_region_t *copy_region = cairo_region_copy (update_region);
          cairo_region_intersect_rectangle (copy_region,
                                            &(cairo_rectangle_int_t) {
                                              0, 0,
                                              update_texture->width, update_texture->height
                                            });
          sit_texture_set_diff (SIT_TEXTURE (self), update_texture, copy_region);
        }
    }

  return SIT_TEXTURE (self);
}

/**
 * sit_memory_texture_new:
 * @width: the width of the texture
 * @height: the height of the texture
 * @format: the format of the data
 * @bytes: the `GBytes` containing the pixel data
 * @stride: rowstride for the data
 *
 * Creates a new texture for a blob of image data.
 *
 * The `GBytes` must contain @stride × @height pixels
 * in the given format.
 *
 * Returns: (type SitMemoryTexture): A newly-created `SitTexture`
 */
SitTexture *
sit_memory_texture_new (int              width,
                        int              height,
                        SitMemoryFormat  format,
                        GBytes          *bytes,
                        gsize            stride)
{
  SitMemoryTexture *self;
  SitMemoryLayout layout = SIT_MEMORY_LAYOUT_SIMPLE (format, width, height, stride);

  g_return_val_if_fail (bytes != NULL, NULL);
  sit_memory_layout_return_val_if_invalid (&layout, NULL);
  g_return_val_if_fail (g_bytes_get_size (bytes) >= layout.size, NULL);

  self = g_object_new (SIT_TYPE_MEMORY_TEXTURE,
                       "width", width,
                       "height", height,
                       "color-state", SIT_COLOR_STATE_SRGB,
                       NULL);

  SIT_TEXTURE (self)->format = format;
  self->bytes = sit_memory_sanitize (g_bytes_ref (bytes), &layout, &self->layout);

  return SIT_TEXTURE (self);
}

SitTexture *
sit_memory_texture_new_subtexture (SitMemoryTexture  *source,
                                   int                x,
                                   int                y,
                                   int                width,
                                   int                height)
{
  SitMemoryLayout sublayout;
  SitTexture *texture = SIT_TEXTURE (source);

  g_return_val_if_fail (SIT_IS_MEMORY_TEXTURE (source), NULL);
  g_return_val_if_fail (x >= 0 && x < texture->width, NULL);
  g_return_val_if_fail (y >= 0 && y < texture->height, NULL);
  g_return_val_if_fail (width > 0 && x + width <= texture->width, NULL);
  g_return_val_if_fail (height > 0 && y + height <= texture->height, NULL);

  sit_memory_layout_init_sublayout (&sublayout,
                                    &source->layout,
                                    &(cairo_rectangle_int_t) { x, y, width, height});

  return sit_memory_texture_new_from_layout (source->bytes,
                                             &sublayout,
                                             sit_texture_get_color_state (texture),
                                             NULL,
                                             NULL);
}

SitMemoryTexture *
sit_memory_texture_from_texture (SitTexture *texture)
{
  SitTexture *result;
  GBytes *bytes;
  guchar *data;
  SitMemoryLayout layout;

  g_return_val_if_fail (SIT_IS_TEXTURE (texture), NULL);

  if (SIT_IS_MEMORY_TEXTURE (texture))
    return g_object_ref (SIT_MEMORY_TEXTURE (texture));

  sit_memory_layout_init (&layout,
                          texture->format,
                          texture->width,
                          texture->height,
                          1);
  data = g_malloc (layout.size);

  sit_texture_do_download (texture, data, &layout, texture->color_state);
  bytes = g_bytes_new_take (data, layout.size);
  result = sit_memory_texture_new_from_layout (bytes,
                                               &layout,
                                               texture->color_state,
                                               NULL, NULL);
  g_bytes_unref (bytes);

  return SIT_MEMORY_TEXTURE (result);
}

GBytes *
sit_memory_texture_get_bytes (SitMemoryTexture *self)
{
  return self->bytes;
}

const SitMemoryLayout *
sit_memory_texture_get_layout (SitMemoryTexture *self)
{
  return &self->layout;
}

