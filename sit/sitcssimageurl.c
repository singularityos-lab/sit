/*
 * Copyright © 2011 Red Hat Inc.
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

#include <string.h>

#include "sitcssimageurlprivate.h"

#include "sitcssimageinvalidprivate.h"
#include "sitcssimagepaintableprivate.h"
#include "sitstyleproviderprivate.h"
#include "sit/css/sitcssdataurlprivate.h"


G_DEFINE_TYPE (SitCssImageUrl, _sit_css_image_url, SIT_TYPE_CSS_IMAGE)

static SitCssImage *
sit_css_image_url_load_image (SitCssImageUrl  *url,
                              GError         **error)
{
  GdkTexture *texture;
  GError *local_error = NULL;

  if (url->loaded_image)
    return url->loaded_image;

  if (url->file == NULL)
    {
      url->loaded_image = sit_css_image_invalid_new ();
      return url->loaded_image;
    }

  texture = gdk_texture_new_from_file (url->file, &local_error);

  if (texture == NULL)
    {
      if (error && local_error)
        {
          char *uri;

          uri = g_file_get_uri (url->file);
          g_set_error (error,
                       SIT_CSS_PARSER_ERROR,
                       SIT_CSS_PARSER_ERROR_FAILED,
                       "Error loading image '%s': %s", uri, local_error->message);
          g_free (uri);
       }

      url->loaded_image = sit_css_image_invalid_new ();
    }
  else
    {
      url->loaded_image = sit_css_image_paintable_new (GDK_PAINTABLE (texture), GDK_PAINTABLE (texture));
      g_object_unref (texture);
    }

  g_clear_error (&local_error);

  return url->loaded_image;
}

static int
sit_css_image_url_get_width (SitCssImage *image)
{
  SitCssImageUrl *url = SIT_CSS_IMAGE_URL (image);

  return _sit_css_image_get_width (sit_css_image_url_load_image (url, NULL));
}

static int
sit_css_image_url_get_height (SitCssImage *image)
{
  SitCssImageUrl *url = SIT_CSS_IMAGE_URL (image);

  return _sit_css_image_get_height (sit_css_image_url_load_image (url, NULL));
}

static double
sit_css_image_url_get_aspect_ratio (SitCssImage *image)
{
  SitCssImageUrl *url = SIT_CSS_IMAGE_URL (image);

  return _sit_css_image_get_aspect_ratio (sit_css_image_url_load_image (url, NULL));
}

static void
sit_css_image_url_snapshot (SitCssImage *image,
                            SitSnapshot *snapshot,
                            double       width,
                            double       height)
{
  SitCssImageUrl *url = SIT_CSS_IMAGE_URL (image);

  sit_css_image_snapshot (sit_css_image_url_load_image (url, NULL), snapshot, width, height);
}

static SitCssImage *
sit_css_image_url_compute (SitCssImage          *image,
                           guint                 property_id,
                           SitCssComputeContext *context)
{
  SitCssImageUrl *url = SIT_CSS_IMAGE_URL (image);
  SitCssImage *copy;
  GError *error = NULL;

  copy = sit_css_image_url_load_image (url, &error);
  if (error)
    {
      SitCssSection *section = sit_css_style_get_section (context->style, property_id);
      sit_style_provider_emit_error (context->provider, section, error);
      g_error_free (error);
    }

  return g_object_ref (copy);
}

static gboolean
sit_css_image_url_equal (SitCssImage *image1,
                         SitCssImage *image2)
{
  SitCssImageUrl *url1 = SIT_CSS_IMAGE_URL (image1);
  SitCssImageUrl *url2 = SIT_CSS_IMAGE_URL (image2);
  
  /* FIXME: We don't save data: urls, so we can't compare them here */
  if (url1->file == NULL || url2->file == NULL)
    return FALSE;

  return g_file_equal (url1->file, url2->file);
}

static gboolean
sit_css_image_url_is_invalid (SitCssImage *image)
{
  SitCssImageUrl *url = SIT_CSS_IMAGE_URL (image);

  return sit_css_image_is_invalid (sit_css_image_url_load_image (url, NULL));
}

static gboolean
sit_css_image_url_is_computed (SitCssImage *image)
{
  return TRUE;
}

static SitCssImage *
sit_css_image_url_resolve (SitCssImage          *image,
                           SitCssComputeContext *context,
                           SitCssValue          *current)
{
  return g_object_ref (image);
}

static gboolean
sit_css_image_url_contains_current_color (SitCssImage *image)
{
  return FALSE;
}


static gboolean
sit_css_image_url_parse (SitCssImage  *image,
                         SitCssParser *parser)
{
  SitCssImageUrl *self = SIT_CSS_IMAGE_URL (image);
  char *url, *scheme;

  url = sit_css_parser_consume_url (parser);
  if (url == NULL)
    return FALSE;

  scheme = g_uri_parse_scheme (url);
  if (scheme && g_ascii_strcasecmp (scheme, "data") == 0)
    {
      GBytes *bytes;
      GError *error = NULL;

      bytes = sit_css_data_url_parse (url, NULL, &error);
      if (bytes)
        {
          GdkTexture *texture;

          texture = gdk_texture_new_from_bytes (bytes, &error);
          g_bytes_unref (bytes);
          if (texture)
            {
              GdkPaintable *paintable = GDK_PAINTABLE (texture);
              self->loaded_image = sit_css_image_paintable_new (paintable, paintable);
            }
          else
            {
              sit_css_parser_emit_error (parser,
                                         sit_css_parser_get_start_location (parser),
                                         sit_css_parser_get_end_location (parser),
                                         error);
              g_clear_error (&error);
            }
        }
      else
        {
          sit_css_parser_emit_error (parser,
                                     sit_css_parser_get_start_location (parser),
                                     sit_css_parser_get_end_location (parser),
                                     error);
          g_clear_error (&error);
        }
    }
  else
    {
      self->file = sit_css_parser_resolve_url (parser, url);
    }

  g_free (url);
  g_free (scheme);

  return TRUE;
}

static void
sit_css_image_url_print (SitCssImage *image,
                         GString     *string)
{
  SitCssImageUrl *url = SIT_CSS_IMAGE_URL (image);

  _sit_css_image_print (sit_css_image_url_load_image (url, NULL), string);
}

static void
sit_css_image_url_dispose (GObject *object)
{
  SitCssImageUrl *url = SIT_CSS_IMAGE_URL (object);

  g_clear_object (&url->file);
  g_clear_object (&url->loaded_image);

  G_OBJECT_CLASS (_sit_css_image_url_parent_class)->dispose (object);
}

static void
_sit_css_image_url_class_init (SitCssImageUrlClass *klass)
{
  SitCssImageClass *image_class = SIT_CSS_IMAGE_CLASS (klass);
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  image_class->get_width = sit_css_image_url_get_width;
  image_class->get_height = sit_css_image_url_get_height;
  image_class->get_aspect_ratio = sit_css_image_url_get_aspect_ratio;
  image_class->compute = sit_css_image_url_compute;
  image_class->snapshot = sit_css_image_url_snapshot;
  image_class->parse = sit_css_image_url_parse;
  image_class->print = sit_css_image_url_print;
  image_class->equal = sit_css_image_url_equal;
  image_class->is_invalid = sit_css_image_url_is_invalid;
  image_class->is_computed = sit_css_image_url_is_computed;
  image_class->contains_current_color = sit_css_image_url_contains_current_color;
  image_class->resolve = sit_css_image_url_resolve;

  object_class->dispose = sit_css_image_url_dispose;
}

static void
_sit_css_image_url_init (SitCssImageUrl *image_url)
{
}

