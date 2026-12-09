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

#include "sitenums.h"
#include <sit/css/sitcss.h>
#include "sit/css/sitcsstokenizerprivate.h"
#include "sit/css/sitcssparserprivate.h"
#include "sitcsstypesprivate.h"
#include "sitcssvalueprivate.h"

G_BEGIN_DECLS

SitCssValue *   _sit_css_blend_mode_value_new         (SitBlendMode       blend_mode);
SitCssValue *   _sit_css_blend_mode_value_try_parse   (SitCssParser      *parser);
SitBlendMode    _sit_css_blend_mode_value_get         (const SitCssValue *value);

SitCssValue *   _sit_css_border_style_value_new       (SitBorderStyle     border_style);
SitCssValue *   _sit_css_border_style_value_try_parse (SitCssParser      *parser);
SitBorderStyle  _sit_css_border_style_value_get       (const SitCssValue *value);

SitCssValue *   _sit_css_font_size_value_new          (SitCssFontSize     size);
SitCssValue *   _sit_css_font_size_value_try_parse    (SitCssParser      *parser);
SitCssFontSize  _sit_css_font_size_value_get          (const SitCssValue *value);
double          sit_css_font_size_get_default_px      (SitStyleProvider  *provider,
                                                       SitCssStyle       *style);

SitCssValue *   _sit_css_font_style_value_new         (PangoStyle         style);
SitCssValue *   _sit_css_font_style_value_try_parse   (SitCssParser      *parser);
PangoStyle      _sit_css_font_style_value_get         (const SitCssValue *value);

SitCssValue *   sit_css_font_weight_value_try_parse   (SitCssParser      *parser);
PangoWeight     sit_css_font_weight_value_get         (const SitCssValue *value);

SitCssValue *   _sit_css_font_stretch_value_new       (PangoStretch       stretch);
SitCssValue *   _sit_css_font_stretch_value_try_parse (SitCssParser      *parser);
PangoStretch    _sit_css_font_stretch_value_get       (const SitCssValue *value);

SitCssValue *         _sit_css_text_decoration_line_value_new     (SitTextDecorationLine  line);
SitTextDecorationLine _sit_css_text_decoration_line_try_parse_one (SitCssParser          *parser,
                                                                   SitTextDecorationLine  base);
SitTextDecorationLine _sit_css_text_decoration_line_value_get     (const SitCssValue     *value);

SitCssValue *          _sit_css_text_decoration_style_value_new   (SitTextDecorationStyle  style);
SitCssValue *          _sit_css_text_decoration_style_value_try_parse (SitCssParser           *parser);
SitTextDecorationStyle _sit_css_text_decoration_style_value_get       (const SitCssValue      *value);

SitCssValue *   _sit_css_area_value_new               (SitCssArea         area);
SitCssValue *   _sit_css_area_value_try_parse         (SitCssParser      *parser);
SitCssArea      _sit_css_area_value_get               (const SitCssValue *value);

SitCssValue *   _sit_css_direction_value_new          (SitCssDirection    direction);
SitCssValue *   _sit_css_direction_value_try_parse    (SitCssParser      *parser);
SitCssDirection _sit_css_direction_value_get          (const SitCssValue *value);

SitCssValue *   _sit_css_play_state_value_new         (SitCssPlayState    play_state);
SitCssValue *   _sit_css_play_state_value_try_parse   (SitCssParser      *parser);
SitCssPlayState _sit_css_play_state_value_get         (const SitCssValue *value);

SitCssValue *   _sit_css_fill_mode_value_new          (SitCssFillMode     fill_mode);
SitCssValue *   _sit_css_fill_mode_value_try_parse    (SitCssParser      *parser);
SitCssFillMode  _sit_css_fill_mode_value_get          (const SitCssValue *value);

SitCssValue *   _sit_css_icon_style_value_new         (SitCssIconStyle    icon_style);
SitCssValue *   _sit_css_icon_style_value_try_parse   (SitCssParser      *parser);
SitCssIconStyle _sit_css_icon_style_value_get         (const SitCssValue *value);

SitCssValue *     _sit_css_font_kerning_value_new       (SitCssFontKerning  kerning);
SitCssValue *     _sit_css_font_kerning_value_try_parse (SitCssParser      *parser);
SitCssFontKerning _sit_css_font_kerning_value_get       (const SitCssValue *value);

SitCssValue *        _sit_css_font_variant_position_value_new       (SitCssFontVariantPosition  position);
SitCssValue *        _sit_css_font_variant_position_value_try_parse (SitCssParser         *parser);
SitCssFontVariantPosition _sit_css_font_variant_position_value_get       (const SitCssValue    *value);

SitCssValue *         _sit_css_font_variant_caps_value_new       (SitCssFontVariantCaps  caps);
SitCssValue *         _sit_css_font_variant_caps_value_try_parse (SitCssParser          *parser);
SitCssFontVariantCaps _sit_css_font_variant_caps_value_get       (const SitCssValue     *value);

SitCssValue *        _sit_css_font_variant_alternate_value_new       (SitCssFontVariantAlternate  alternates);
SitCssValue *        _sit_css_font_variant_alternate_value_try_parse (SitCssParser         *parser);
SitCssFontVariantAlternate _sit_css_font_variant_alternate_value_get       (const SitCssValue    *value);

SitCssValue *        _sit_css_font_variant_ligature_value_new          (SitCssFontVariantLigature  ligatures);
SitCssFontVariantLigature _sit_css_font_variant_ligature_try_parse_one (SitCssParser               *parser,
                                                                        SitCssFontVariantLigature   base);
SitCssFontVariantLigature _sit_css_font_variant_ligature_value_get     (const SitCssValue          *value);

SitCssValue *        _sit_css_font_variant_numeric_value_new          (SitCssFontVariantNumeric     numeric);
SitCssFontVariantNumeric _sit_css_font_variant_numeric_try_parse_one (SitCssParser               *parser,
                                                                      SitCssFontVariantNumeric    base);
SitCssFontVariantNumeric _sit_css_font_variant_numeric_value_get     (const SitCssValue          *value);


SitCssValue *        _sit_css_font_variant_east_asian_value_new          (SitCssFontVariantEastAsian east_asian);
SitCssFontVariantEastAsian _sit_css_font_variant_east_asian_try_parse_one (SitCssParser               *parser,
                                                                      SitCssFontVariantEastAsian base);
SitCssFontVariantEastAsian _sit_css_font_variant_east_asian_value_get     (const SitCssValue          *value);

SitCssValue *          _sit_css_text_transform_value_new       (SitTextTransform transform);
SitCssValue *          _sit_css_text_transform_value_try_parse (SitCssParser           *parser);
SitTextTransform       _sit_css_text_transform_value_get       (const SitCssValue      *value);
G_END_DECLS

