/*
 * Copyright © 2017 Red Hat Inc.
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

#include <sit/css/sitcss.h>
#include "sit/css/sitcsstokenizerprivate.h"
#include "sit/css/sitcssparserprivate.h"
#include "sitcssvalueprivate.h"

G_BEGIN_DECLS

SitCssValue *   sit_css_filter_value_new_none           (void);
SitCssValue *   sit_css_filter_value_parse              (SitCssParser           *parser);

gboolean        sit_css_filter_value_is_none            (const SitCssValue      *filter);

double          sit_css_filter_value_push_snapshot      (const SitCssValue      *filter,
                                                         SitSnapshot            *snapshot);
void            sit_css_filter_value_pop_snapshot       (const SitCssValue      *filter,
                                                         const graphene_rect_t  *bounds,
                                                         SitSnapshot            *snapshot);

G_END_DECLS

