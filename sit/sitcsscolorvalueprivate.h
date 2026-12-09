/* GTK - The GIMP Toolkit
 * Copyright (C) 2010 Carlos Garnacho <carlosg@gnome.org>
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

#pragma once

#include <sit/css/sitcss.h>
#include "sit/css/sitcsstokenizerprivate.h"
#include "sit/css/sitcssparserprivate.h"
#include "sitcssvalueprivate.h"
#include "sitcsscolorprivate.h"

G_BEGIN_DECLS

SitCssValue *   sit_css_color_value_new_transparent     (void) G_GNUC_PURE;
SitCssValue *   sit_css_color_value_new_white           (void) G_GNUC_PURE;
SitCssValue *   sit_css_color_value_new_current_color   (void) G_GNUC_PURE;
SitCssValue *   sit_css_color_value_new_name            (const char     *name) G_GNUC_PURE;

gboolean        sit_css_color_value_can_parse           (SitCssParser   *parser);
SitCssValue *   sit_css_color_value_parse               (SitCssParser   *parser);

const SitRGBA * sit_css_color_value_get_rgba            (const SitCssValue *color) G_GNUC_CONST;

SitCssValue *   sit_css_color_value_new_color           (SitCssColorSpace color_space,
                                                         gboolean         serialize_as_rgb,
                                                         const float      values[4],
                                                         gboolean         missing[4]) G_GNUC_PURE;

const SitCssColor *
                sit_css_color_value_get_color           (const SitCssValue *color) G_GNUC_CONST;

float           sit_css_color_value_get_coord           (const SitCssValue *color,
                                                         SitCssColorSpace   color_space,
                                                         gboolean           legacy_srgb,
                                                         guint              coord);

G_END_DECLS

