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

#pragma once

#include <cairo.h>
#include <glib-object.h>

#include <sit/css/sitcss.h>
#include "sit/css/sitcsstokenizerprivate.h"
#include "sit/css/sitcssparserprivate.h"
#include "sit/sitcsstypesprivate.h"
#include "sit/sitcssvariablesetprivate.h"
#include "sit/sitcssvalueprivate.h"
#include "sit/render/sitrendersnapshot.h"
#include "sit/sitstyleprovider.h"

G_BEGIN_DECLS

#define SIT_TYPE_CSS_IMAGE           (_sit_css_image_get_type ())
#define SIT_CSS_IMAGE(obj)           (G_TYPE_CHECK_INSTANCE_CAST (obj, SIT_TYPE_CSS_IMAGE, SitCssImage))
#define SIT_CSS_IMAGE_CLASS(cls)     (G_TYPE_CHECK_CLASS_CAST (cls, SIT_TYPE_CSS_IMAGE, SitCssImageClass))
#define SIT_IS_CSS_IMAGE(obj)        (G_TYPE_CHECK_INSTANCE_TYPE (obj, SIT_TYPE_CSS_IMAGE))
#define SIT_IS_CSS_IMAGE_CLASS(obj)  (G_TYPE_CHECK_CLASS_TYPE (obj, SIT_TYPE_CSS_IMAGE))
#define SIT_CSS_IMAGE_GET_CLASS(obj) (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_CSS_IMAGE, SitCssImageClass))

typedef struct _SitCssImage           SitCssImage;
typedef struct _SitCssImageClass      SitCssImageClass;

struct _SitCssImage
{
  GObject parent;
};

struct _SitCssImageClass
{
  GObjectClass parent_class;

  /* width of image or 0 if it has no width (optional) */
  int          (* get_width)                       (SitCssImage                *image);
  /* height of image or 0 if it has no height (optional) */
  int          (* get_height)                      (SitCssImage                *image);
  /* aspect ratio (width / height) of image or 0 if it has no aspect ratio (optional) */
  double       (* get_aspect_ratio)                (SitCssImage                *image);

  /* create "computed value" in CSS terms, returns a new reference */
  SitCssImage *(* compute)                         (SitCssImage                *image,
                                                    guint                       property_id,
                                                    SitCssComputeContext       *context);
  /* compare two images for equality */
  gboolean     (* equal)                           (SitCssImage                *image1,
                                                    SitCssImage                *image2);
  /* transition between start and end image (end may be NULL), returns new reference (optional) */
  SitCssImage *(* transition)                      (SitCssImage                *start,
                                                    SitCssImage                *end,
                                                    guint                       property_id,
                                                    double                      progress);

  /* draw to 0,0 with the given width and height */
  void         (* snapshot)                        (SitCssImage                *image,
                                                    SitSnapshot                *snapshot,
                                                    double                      width,
                                                    double                      height);
  /* is this image to be considered invalid (see https://drafts.csswg.org/css-images-4/#invalid-image for details) */
  gboolean     (* is_invalid)                      (SitCssImage                *image);
  /* does this image change based on timestamp? (optional) */
  gboolean     (* is_dynamic)                      (SitCssImage                *image);
  /* get image for given timestamp or @image when not dynamic (optional) */
  SitCssImage *(* get_dynamic_image)               (SitCssImage                *image,
                                                    gint64                      monotonic_time);
  /* parse CSS, return TRUE on success */
  gboolean     (* parse)                           (SitCssImage                *image,
                                                    SitCssParser               *parser);
  /* print to CSS */
  void         (* print)                           (SitCssImage                *image,
                                                    GString                    *string);
  gboolean     (* is_computed)                     (SitCssImage                *image);
  gboolean     (* contains_current_color)          (SitCssImage                *image);
  SitCssImage *( * resolve)                        (SitCssImage                *image,
                                                    SitCssComputeContext       *context,
                                                    SitCssValue                *current_color);
};

GType          _sit_css_image_get_type             (void) G_GNUC_CONST;

gboolean       _sit_css_image_can_parse            (SitCssParser               *parser);
SitCssImage *  _sit_css_image_new_parse            (SitCssParser               *parser);

int            _sit_css_image_get_width            (SitCssImage                *image) G_GNUC_PURE;
int            _sit_css_image_get_height           (SitCssImage                *image) G_GNUC_PURE;
double         _sit_css_image_get_aspect_ratio     (SitCssImage                *image) G_GNUC_PURE;

SitCssImage *  _sit_css_image_compute              (SitCssImage                *image,
                                                    guint                       property_id,
                                                    SitCssComputeContext       *context);
gboolean       _sit_css_image_equal                (SitCssImage                *image1,
                                                    SitCssImage                *image2) G_GNUC_PURE;
SitCssImage *  _sit_css_image_transition           (SitCssImage                *start,
                                                    SitCssImage                *end,
                                                    guint                       property_id,
                                                    double                      progress);

void           sit_css_image_snapshot              (SitCssImage                *image,
                                                    SitSnapshot                *snapshot,
                                                    double                      width,
                                                    double                      height);
gboolean       sit_css_image_is_invalid            (SitCssImage                *image) G_GNUC_PURE;
gboolean       sit_css_image_is_dynamic            (SitCssImage                *image) G_GNUC_PURE;
SitCssImage *  sit_css_image_get_dynamic_image     (SitCssImage                *image,
                                                    gint64                      monotonic_time);
void           _sit_css_image_print                (SitCssImage                *image,
                                                    GString                    *string);
char *         sit_css_image_to_string             (SitCssImage                *image);

void           _sit_css_image_get_concrete_size    (SitCssImage                *image,
                                                    double                      specified_width,
                                                    double                      specified_height,
                                                    double                      default_width,
                                                    double                      default_height,
                                                    double                     *concrete_width,
                                                    double                     *concrete_height);
cairo_surface_t *
               _sit_css_image_get_surface          (SitCssImage                *image,
                                                    cairo_surface_t            *target,
                                                    int                         surface_width,
                                                    int                         surface_height);
gboolean       sit_css_image_is_computed           (SitCssImage                *image) G_GNUC_PURE;

gboolean       sit_css_image_contains_current_color (SitCssImage *image) G_GNUC_PURE;

SitCssImage *  sit_css_image_resolve                (SitCssImage          *image,
                                                     SitCssComputeContext *context,
                                                     SitCssValue          *current_color);

G_END_DECLS

