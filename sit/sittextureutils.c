/* Copyright (C) 2016 Red Hat, Inc.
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

#include "sittextureutilsprivate.h"
#include "sitscalerprivate.h"
#include "sit/display/sittextureprivate.h"

/* {{{ Scaled paintable API */

static SitPaintable *
sit_paintable_new_from_bytes_scaled (GBytes *bytes,
                                     double  scale)
{
  if (sit_texture_can_load (bytes))
    {
      /* We know these formats can't be scaled */
      return SIT_PAINTABLE (sit_texture_new_from_bytes (bytes, NULL));
    }
  else if (scale == 1)
    {
      return SIT_PAINTABLE (sit_texture_new_from_svg_bytes (bytes, scale, FALSE, NULL, 0, NULL));
    }
  else
    {
      SitTexture *texture;
      SitPaintable *paintable;

      texture = sit_texture_new_from_svg_bytes (bytes, scale, FALSE, NULL, 0, NULL);
      if (texture)
        {
          paintable = sit_scaler_new (SIT_PAINTABLE (texture), scale);
          g_object_unref (texture);
          return paintable;
        }
    }

  return NULL;
}

SitPaintable *
sit_paintable_new_from_filename_scaled (const char *filename,
                                        double      scale)
{
  char *contents;
  gsize length;
  GBytes *bytes;
  SitPaintable *paintable;

  if (!g_file_get_contents (filename, &contents, &length, NULL))
    return NULL;

  bytes = g_bytes_new_take (contents, length);

  paintable = sit_paintable_new_from_bytes_scaled (bytes, scale);

  g_bytes_unref (bytes);

  return paintable;
}

SitPaintable *
sit_paintable_new_from_resource_scaled (const char *path,
                                        double      scale)
{
  GBytes *bytes;
  SitPaintable *paintable;

  bytes = g_resources_lookup_data (path, G_RESOURCE_LOOKUP_FLAGS_NONE, NULL);
  if (!bytes)
    return NULL;

  paintable = sit_paintable_new_from_bytes_scaled (bytes, scale);

  g_bytes_unref (bytes);

  return paintable;
}

SitPaintable *
sit_paintable_new_from_file_scaled (GFile  *file,
                                    double  scale)
{
  GBytes *bytes;
  SitPaintable *paintable;

  bytes = g_file_load_bytes (file, NULL, NULL, NULL);
  if (!bytes)
    return NULL;

  paintable = sit_paintable_new_from_bytes_scaled (bytes, scale);

  g_bytes_unref (bytes);

  return paintable;
}

/* }}} */
/* vim:set foldmethod=marker: */
