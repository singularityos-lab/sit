/* GTK - The GIMP Toolkit
 * Copyright (C) 2011 Red Hat, Inc.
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

#include "sitcssimagevalueprivate.h"

#include "sitcssimagecrossfadeprivate.h"

struct _SitCssValue {
  SIT_CSS_VALUE_BASE
  SitCssImage *image;
};

static void
sit_css_value_image_free (SitCssValue *value)
{
  g_object_unref (value->image);
  g_free (value);
}

static SitCssValue *
sit_css_value_image_compute (SitCssValue          *value,
                             guint                 property_id,
                             SitCssComputeContext *context)
{
  SitCssImage *image, *computed;
  
  image = _sit_css_image_value_get_image (value);

  if (image == NULL)
    return sit_css_value_ref (value);

  computed = _sit_css_image_compute (image, property_id, context);

  if (computed == image)
    {
      g_object_unref (computed);
      return sit_css_value_ref (value);
    }

  return _sit_css_image_value_new (computed);
}

static SitCssValue *
sit_css_value_image_resolve (SitCssValue          *value,
                             SitCssComputeContext *context,
                             SitCssValue          *current_color)
{
  if (!sit_css_value_contains_current_color (value))
    return sit_css_value_ref (value);

  return _sit_css_image_value_new (sit_css_image_resolve (_sit_css_image_value_get_image (value), context, current_color));
}

static gboolean
sit_css_value_image_equal (const SitCssValue *value1,
                           const SitCssValue *value2)
{
  return _sit_css_image_equal (value1->image, value2->image);
}

static SitCssValue *
sit_css_value_image_transition (SitCssValue *start,
                                SitCssValue *end,
                                guint        property_id,
                                double       progress)
{
  SitCssImage *transition;

  transition = _sit_css_image_transition (_sit_css_image_value_get_image (start),
                                          _sit_css_image_value_get_image (end),
                                          property_id,
                                          progress);
      
  return _sit_css_image_value_new (transition);
}

static gboolean
sit_css_value_image_is_dynamic (const SitCssValue *value)
{
  SitCssImage *image = _sit_css_image_value_get_image (value);

  if (image == NULL)
    return FALSE;

  return sit_css_image_is_dynamic (image);
}

static SitCssValue *
sit_css_value_image_get_dynamic_value (SitCssValue *value,
                                       gint64       monotonic_time)
{
  SitCssImage *image, *dynamic;
  
  image = _sit_css_image_value_get_image (value);
  if (image == NULL)
    return sit_css_value_ref (value);

  dynamic = sit_css_image_get_dynamic_image (image, monotonic_time);
  if (dynamic == image)
    {
      g_object_unref (dynamic);
      return sit_css_value_ref (value);
    }

  return _sit_css_image_value_new (dynamic);
}

static void
sit_css_value_image_print (const SitCssValue *value,
                           GString           *string)
{
  if (value->image)
    _sit_css_image_print (value->image, string);
  else
    g_string_append (string, "none");
}

static const SitCssValueClass SIT_CSS_VALUE_IMAGE = {
  "SitCssImageValue",
  sit_css_value_image_free,
  sit_css_value_image_compute,
  sit_css_value_image_resolve,
  sit_css_value_image_equal,
  sit_css_value_image_transition,
  sit_css_value_image_is_dynamic,
  sit_css_value_image_get_dynamic_value,
  sit_css_value_image_print
};

SitCssValue *
_sit_css_image_value_new (SitCssImage *image)
{
  static SitCssValue image_none_singleton = { &SIT_CSS_VALUE_IMAGE, 1, 1, 0, 0, NULL };
  SitCssValue *value;

  if (image == NULL)
    return sit_css_value_ref (&image_none_singleton);

  value = sit_css_value_new (SitCssValue, &SIT_CSS_VALUE_IMAGE);
  value->image = image;
  value->is_computed = sit_css_image_is_computed (image);
  value->contains_current_color = sit_css_image_contains_current_color (image);

  return value;
}

SitCssImage *
_sit_css_image_value_get_image (const SitCssValue *value)
{
  g_return_val_if_fail (value->class == &SIT_CSS_VALUE_IMAGE, NULL);

  return value->image;
}
