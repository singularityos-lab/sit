/*
 * Copyright © 2016 Benjamin Otte <otte@gnome.org>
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
 */

#pragma once

#include "sitcssnumbervalueprivate.h"

G_BEGIN_DECLS

SitCssValue *   sit_css_calc_value_parse            (SitCssParser           *parser,
                                                     SitCssNumberParseFlags  flags,
                                                     SitCssNumberParseContext *ctx);
SitCssValue *   sit_css_clamp_value_parse           (SitCssParser           *parser,
                                                     SitCssNumberParseFlags  flags,
                                                     SitCssNumberParseContext *ctx,
                                                     guint                   type);
SitCssValue *   sit_css_round_value_parse           (SitCssParser           *parser,
                                                     SitCssNumberParseFlags  flags,
                                                     SitCssNumberParseContext *ctx,
                                                     guint                   type);
SitCssValue *   sit_css_arg2_value_parse            (SitCssParser           *parser,
                                                     SitCssNumberParseFlags  flags,
                                                     SitCssNumberParseContext *ctx,
                                                     guint                   min_args,
                                                     guint                   max_args,
                                                     const char             *function,
                                                     guint                   type);
SitCssValue *   sit_css_argn_value_parse            (SitCssParser           *parser,
                                                     SitCssNumberParseFlags  flags,
                                                     SitCssNumberParseContext *ctx,
                                                     const char             *function,
                                                     guint                   type);

G_END_DECLS
