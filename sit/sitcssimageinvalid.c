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

#include "sitcssimageinvalidprivate.h"

G_DEFINE_TYPE (SitCssImageInvalid, sit_css_image_invalid, SIT_TYPE_CSS_IMAGE)

static void
sit_css_image_invalid_snapshot (SitCssImage *image,
                                SitSnapshot *snapshot,
                                double       width,
                                double       height)
{
}

static gboolean
sit_css_image_invalid_equal (SitCssImage *image1,
                             SitCssImage *image2)
{
  return TRUE;
}

static void
sit_css_image_invalid_print (SitCssImage *image,
                             GString     *string)
{
  g_string_append (string, "none /* invalid image */");
}

static gboolean
sit_css_image_invalid_is_invalid (SitCssImage *image)
{
  return TRUE;
}

static void
sit_css_image_invalid_class_init (SitCssImageInvalidClass *klass)
{
  SitCssImageClass *image_class = SIT_CSS_IMAGE_CLASS (klass);

  image_class->snapshot = sit_css_image_invalid_snapshot;
  image_class->print = sit_css_image_invalid_print;
  image_class->equal = sit_css_image_invalid_equal;
  image_class->is_invalid = sit_css_image_invalid_is_invalid;
}

static void
sit_css_image_invalid_init (SitCssImageInvalid *image_invalid)
{
}

SitCssImage *
sit_css_image_invalid_new (void)
{
  return g_object_new (SIT_TYPE_CSS_IMAGE_INVALID, NULL);
}
