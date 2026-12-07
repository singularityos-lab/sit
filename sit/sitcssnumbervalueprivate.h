/*
 * Copyright © 2012 Red Hat Inc.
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
 * Authors: Alexander Larsson <alexl@gnome.org>
 */

#pragma once

#include <sit/css/sitcss.h>
#include "sit/css/sitcsstokenizerprivate.h"
#include "sit/css/sitcssparserprivate.h"
#include "sitcsstypesprivate.h"
#include "sitcssvalueprivate.h"
#include "sitcsscolorprivate.h"

G_BEGIN_DECLS

typedef enum /*< skip >*/ {
  SIT_CSS_POSITIVE_ONLY = (1 << 0),
  SIT_CSS_PARSE_PERCENT = (1 << 1),
  SIT_CSS_PARSE_NUMBER = (1 << 2),
  SIT_CSS_PARSE_LENGTH = (1 << 3),
  SIT_CSS_PARSE_ANGLE = (1 << 4),
  SIT_CSS_PARSE_TIME = (1 << 5)
} SitCssNumberParseFlags;

typedef struct
{
  /* Context needed when parsing numbers */
  SitCssValue *color;
  SitCssColorSpace color_space;
  gboolean legacy_rgb_scale; /* r, g, b must be scaled to 255 */
} SitCssNumberParseContext;

#define SIT_CSS_PARSE_DIMENSION (SIT_CSS_PARSE_LENGTH|SIT_CSS_PARSE_ANGLE|SIT_CSS_PARSE_TIME)

SitCssValue *   sit_css_dimension_value_new         (double                  value,
                                                     SitCssUnit              unit);

SitCssValue *   sit_css_number_value_new            (double                  value,
                                                     SitCssUnit              unit);
gboolean        sit_css_number_value_can_parse      (SitCssParser           *parser);
SitCssValue *   sit_css_number_value_parse          (SitCssParser           *parser,
                                                     SitCssNumberParseFlags  flags);

SitCssValue *   sit_css_number_value_parse_with_context (SitCssParser             *parser,
                                                         SitCssNumberParseFlags    flags,
                                                         SitCssNumberParseContext *context);

SitCssDimension sit_css_number_value_get_dimension  (const SitCssValue      *value) G_GNUC_PURE;
gboolean        sit_css_number_value_has_percent    (const SitCssValue      *value) G_GNUC_PURE;
SitCssValue *   sit_css_number_value_multiply       (SitCssValue            *value,
                                                     double                  factor);
SitCssValue *   sit_css_number_value_add            (SitCssValue            *value1,
                                                     SitCssValue            *value2);
SitCssValue *   sit_css_number_value_try_add        (SitCssValue            *value1,
                                                     SitCssValue            *value2);
double          sit_css_number_value_get            (const SitCssValue      *number,
                                                     double                  one_hundred_percent) G_GNUC_PURE;
double          sit_css_number_value_get_canonical  (SitCssValue            *number,
                                                     double                  one_hundred_percent) G_GNUC_PURE;

gboolean        sit_css_dimension_value_is_zero     (const SitCssValue      *value) G_GNUC_PURE;

SitCssValue *   sit_css_number_value_new_color_component (SitCssValue      *color,
                                                          SitCssColorSpace  color_space,
                                                          gboolean          legacy_srgb,
                                                          guint             coord);

enum {
  ROUND_NEAREST,
  ROUND_UP,
  ROUND_DOWN,
  ROUND_TO_ZERO,
};

SitCssValue *   sit_css_math_value_new              (guint                    type,
                                                     guint                    mode,
                                                     SitCssValue            **values,
                                                     guint                    n_values);

G_END_DECLS

