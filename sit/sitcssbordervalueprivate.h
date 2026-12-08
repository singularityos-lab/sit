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
#include "sitcssnumbervalueprivate.h"
#include "sitcssvalueprivate.h"

G_BEGIN_DECLS

SitCssValue *   _sit_css_border_value_new           (SitCssValue            *top,
                                                     SitCssValue            *right,
                                                     SitCssValue            *bottom,
                                                     SitCssValue            *left);
SitCssValue *   _sit_css_border_value_parse         (SitCssParser           *parser,
                                                     SitCssNumberParseFlags  flags,
                                                     gboolean                allow_auto,
                                                     gboolean                allow_fill);

SitCssValue *   _sit_css_border_value_get_top       (const SitCssValue      *value);
SitCssValue *   _sit_css_border_value_get_right     (const SitCssValue      *value);
SitCssValue *   _sit_css_border_value_get_bottom    (const SitCssValue      *value);
SitCssValue *   _sit_css_border_value_get_left      (const SitCssValue      *value);


G_END_DECLS

