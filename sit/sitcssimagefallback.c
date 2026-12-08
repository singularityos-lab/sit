/*
 * Copyright © 2016 Red Hat Inc.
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
 * Authors: Matthias Clasen <mclasen@redhat.com>
 */

#include "config.h"

#include "sitcssimagefallbackprivate.h"
#include "sitcsscolorvalueprivate.h"
#include "sitcsscolorvalueprivate.h"

#include "sitstyleproviderprivate.h"

G_DEFINE_TYPE (SitCssImageFallback, _sit_css_image_fallback, SIT_TYPE_CSS_IMAGE)

static int
sit_css_image_fallback_get_width (SitCssImage *image)
{
  SitCssImageFallback *fallback = SIT_CSS_IMAGE_FALLBACK (image);

  if (fallback->used < 0)
    return 0;

  return _sit_css_image_get_width (fallback->images[fallback->used]);
}

static int
sit_css_image_fallback_get_height (SitCssImage *image)
{
  SitCssImageFallback *fallback = SIT_CSS_IMAGE_FALLBACK (image);

  if (fallback->used < 0)
    return 0;

  return _sit_css_image_get_height (fallback->images[fallback->used]);
}

static double
sit_css_image_fallback_get_aspect_ratio (SitCssImage *image)
{
  SitCssImageFallback *fallback = SIT_CSS_IMAGE_FALLBACK (image);

  if (fallback->used < 0)
    return 0;

  return _sit_css_image_get_aspect_ratio (fallback->images[fallback->used]);
}

static void
sit_css_image_fallback_snapshot (SitCssImage *image,
                                 SitSnapshot *snapshot,
                                 double       width,
                                 double       height)
{
  SitCssImageFallback *fallback = SIT_CSS_IMAGE_FALLBACK (image);

  if (fallback->used < 0)
    {
      if (fallback->color)
        {
          const GdkRGBA *color;

          color = sit_css_color_value_get_rgba (fallback->color);

          if (!gdk_rgba_is_clear (color))
            sit_snapshot_append_color (snapshot, color,
                                       &GRAPHENE_RECT_INIT (0, 0, width, height));
        }
      else
        {
          sit_snapshot_append_color (snapshot, &(GdkRGBA) {1, 0, 0, 1},
                                     &GRAPHENE_RECT_INIT (0, 0, width, height));
        }
    }
  else
    sit_css_image_snapshot (fallback->images[fallback->used], snapshot, width, height);
}

static void
sit_css_image_fallback_print (SitCssImage *image,
                              GString     *string)
{
  SitCssImageFallback *fallback = SIT_CSS_IMAGE_FALLBACK (image);
  int i;

  g_string_append (string, "image(");
  for (i = 0; i < fallback->n_images; i++)
    {
      if (i > 0)
        g_string_append (string, ",");
      _sit_css_image_print (fallback->images[i], string);
    }
  if (fallback->color)
    {
      if (fallback->n_images > 0)
        g_string_append (string, ",");
      sit_css_value_print (fallback->color, string);
    }

  g_string_append (string, ")");
}

static void
sit_css_image_fallback_dispose (GObject *object)
{
  SitCssImageFallback *fallback = SIT_CSS_IMAGE_FALLBACK (object);
  int i;

  for (i = 0; i < fallback->n_images; i++)
    g_object_unref (fallback->images[i]);
  g_free (fallback->images);
  fallback->images = NULL;

  if (fallback->color)
    {
      sit_css_value_unref (fallback->color);
      fallback->color = NULL;
    }

  G_OBJECT_CLASS (_sit_css_image_fallback_parent_class)->dispose (object);
}


static SitCssImage *
sit_css_image_fallback_compute (SitCssImage          *image,
                                guint                 property_id,
                                SitCssComputeContext *context)
{
  SitCssImageFallback *fallback = SIT_CSS_IMAGE_FALLBACK (image);
  SitCssImageFallback *copy;
  int i;

  if (fallback->used < 0)
    {
      SitCssValue *computed_color = NULL;

      if (fallback->color)
        computed_color = sit_css_value_compute (fallback->color,
                                                property_id,
                                                context);

      /* image($color) that didn't change */
      if (computed_color && !fallback->images &&
          computed_color == fallback->color)
        return g_object_ref (image);

      copy = g_object_new (_sit_css_image_fallback_get_type (), NULL);
      copy->n_images = fallback->n_images;
      copy->images = g_new (SitCssImage *, fallback->n_images);
      for (i = 0; i < fallback->n_images; i++)
        {
          copy->images[i] = _sit_css_image_compute (fallback->images[i],
                                                    property_id,
                                                    context);

          if (sit_css_image_is_invalid (copy->images[i]))
            continue;

          if (copy->used < 0)
            copy->used = i;
        }

      copy->color = computed_color;

      return SIT_CSS_IMAGE (copy);
    }
  else
    return SIT_CSS_IMAGE (g_object_ref (fallback));
}

typedef struct
{
  SitCssValue *color;
  GPtrArray *images;
} ParseData;

static guint
sit_css_image_fallback_parse_arg (SitCssParser *parser,
                                  guint         arg,
                                  gpointer      _data)
{
  ParseData *data = _data;

  if (data->color != NULL)
    {
      sit_css_parser_error_syntax (parser, "The color must be the last parameter");
      return 0;
    }
  else if (_sit_css_image_can_parse (parser))
    {
      SitCssImage *image = _sit_css_image_new_parse (parser);
      if (image == NULL)
        return 0;

      if (!data->images)
        data->images = g_ptr_array_new_with_free_func (g_object_unref);

      g_ptr_array_add (data->images, image);
      return 1;
    }
  else
    {
      data->color = sit_css_color_value_parse (parser);
      if (data->color == NULL)
        return 0;

      return 1;
    }
}

static gboolean
sit_css_image_fallback_parse (SitCssImage  *image,
                              SitCssParser *parser)
{
  SitCssImageFallback *self = SIT_CSS_IMAGE_FALLBACK (image);
  ParseData data = { NULL, NULL };

  if (!sit_css_parser_has_function (parser, "image"))
    {
      sit_css_parser_error_syntax (parser, "Expected 'image('");
      return FALSE;
    }

  if (!sit_css_parser_consume_function (parser, 1, G_MAXUINT, sit_css_image_fallback_parse_arg, &data))
    {
      g_clear_pointer (&data.color, sit_css_value_unref);
      if (data.images)
        g_ptr_array_free (data.images, TRUE);
      return FALSE;
    }

  self->color = data.color;
  if (data.images)
    {
      self->n_images = data.images->len;
      self->images = (SitCssImage **) g_ptr_array_free (data.images, FALSE);
    }
  else
    {
      self->n_images = 0;
      self->images = NULL;
    }

  return TRUE;
}

static gboolean
sit_css_image_fallback_equal (SitCssImage *image1,
                              SitCssImage *image2)
{
  SitCssImageFallback *fallback1 = SIT_CSS_IMAGE_FALLBACK (image1);
  SitCssImageFallback *fallback2 = SIT_CSS_IMAGE_FALLBACK (image2);

  if (fallback1->used < 0)
    {
      if (fallback2->used >= 0)
        return FALSE;

      return sit_css_value_equal (fallback1->color, fallback2->color);
    }

  if (fallback2->used < 0)
    return FALSE;

  return _sit_css_image_equal (fallback1->images[fallback1->used],
                               fallback2->images[fallback2->used]);
}

static gboolean
sit_css_image_fallback_is_computed (SitCssImage *image)
{
  SitCssImageFallback *fallback = SIT_CSS_IMAGE_FALLBACK (image);

  if (fallback->used < 0)
    {
      guint i;

      if (fallback->color && !fallback->images)
        return sit_css_value_is_computed (fallback->color);

      for (i = 0; i < fallback->n_images; i++)
        {
          if (!sit_css_image_is_computed (fallback->images[i]))
            {
              return FALSE;
            }
        }
    }

  return TRUE;
}

static gboolean
sit_css_image_fallback_contains_current_color (SitCssImage *image)
{
  SitCssImageFallback *fallback = SIT_CSS_IMAGE_FALLBACK (image);

  if (fallback->used < 0)
    {
      guint i;

      if (fallback->color && !fallback->images)
        return sit_css_value_contains_current_color (fallback->color);

      for (i = 0; i < fallback->n_images; i++)
        {
          if (sit_css_image_contains_current_color (fallback->images[i]))
            return TRUE;
        }

      return FALSE;
    }

  return sit_css_image_contains_current_color (fallback->images[fallback->used]);
}

static SitCssImage *
sit_css_image_fallback_resolve (SitCssImage          *image,
                                SitCssComputeContext *context,
                                SitCssValue          *current_color)
{
  SitCssImageFallback *fallback = SIT_CSS_IMAGE_FALLBACK (image);
  SitCssImageFallback *resolved;
  int i;

  if (!sit_css_image_fallback_contains_current_color (image))
    return g_object_ref (image);

  if (fallback->used < 0)
    {
      SitCssValue *resolved_color = NULL;

      if (fallback->color)
        resolved_color = sit_css_value_resolve (fallback->color, context, current_color);

      /* image($color) that didn't change */
      if (resolved_color && !fallback->images && resolved_color == fallback->color)
        return g_object_ref (image);

      resolved = g_object_new (_sit_css_image_fallback_get_type (), NULL);
      resolved->n_images = fallback->n_images;
      resolved->images = g_new (SitCssImage *, fallback->n_images);
      for (i = 0; i < fallback->n_images; i++)
        {
          resolved->images[i] = sit_css_image_resolve (fallback->images[i], context, current_color);

          if (sit_css_image_is_invalid (resolved->images[i]))
            continue;

          if (resolved->used < 0)
            resolved->used = i;
        }

      resolved->color = resolved_color;

      return SIT_CSS_IMAGE (resolved);
    }
  else
    return sit_css_image_resolve (fallback->images[fallback->used], context, current_color);
}

static void
_sit_css_image_fallback_class_init (SitCssImageFallbackClass *klass)
{
  SitCssImageClass *image_class = SIT_CSS_IMAGE_CLASS (klass);
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  image_class->get_width = sit_css_image_fallback_get_width;
  image_class->get_height = sit_css_image_fallback_get_height;
  image_class->get_aspect_ratio = sit_css_image_fallback_get_aspect_ratio;
  image_class->snapshot = sit_css_image_fallback_snapshot;
  image_class->parse = sit_css_image_fallback_parse;
  image_class->compute = sit_css_image_fallback_compute;
  image_class->print = sit_css_image_fallback_print;
  image_class->equal = sit_css_image_fallback_equal;
  image_class->is_computed = sit_css_image_fallback_is_computed;
  image_class->contains_current_color = sit_css_image_fallback_contains_current_color;
  image_class->resolve = sit_css_image_fallback_resolve;

  object_class->dispose = sit_css_image_fallback_dispose;
}

static void
_sit_css_image_fallback_init (SitCssImageFallback *image_fallback)
{
  image_fallback->used = -1;
}

SitCssImage *
_sit_css_image_fallback_new_for_color (SitCssValue *color)
{
  SitCssImageFallback *image;

  image = g_object_new (SIT_TYPE_CSS_IMAGE_FALLBACK, NULL);
  image->color = sit_css_value_ref (color);

  return (SitCssImage *)image;
}
