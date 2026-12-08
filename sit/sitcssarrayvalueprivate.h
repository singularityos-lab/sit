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
#include "sitcssvalueprivate.h"
#include "sittypes.h"

G_BEGIN_DECLS

SitCssValue *       _sit_css_array_value_new            (SitCssValue           *content);
SitCssValue *       _sit_css_array_value_new_from_array (SitCssValue          **values,
                                                         guint                  n_values);
SitCssValue *       _sit_css_array_value_parse          (SitCssParser          *parser,
                                                         SitCssValue *          (* parse_func) (SitCssParser *));

SitCssValue *       _sit_css_array_value_get_nth        (SitCssValue           *value,
                                                         guint                  i);
guint               _sit_css_array_value_get_n_values   (const SitCssValue     *value) G_GNUC_PURE;

G_END_DECLS

