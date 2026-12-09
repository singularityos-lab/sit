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

#include "sitcssenumvalueprivate.h"

#include "sitcssstyleprivate.h"
#include "sitcssnumbervalueprivate.h"
#include "sitstyleproviderprivate.h"
#include "sitsettingsprivate.h"

#include "sitpopcountprivate.h"

/* repeated API */

struct _SitCssValue {
  SIT_CSS_VALUE_BASE
  int value;
  const char *name;
};

static void
sit_css_value_enum_free (SitCssValue *value)
{
  g_free (value);
}

static SitCssValue *
sit_css_value_enum_compute (SitCssValue          *value,
                            guint                 property_id,
                            SitCssComputeContext *context)
{
  return sit_css_value_ref (value);
}

static gboolean
sit_css_value_enum_equal (const SitCssValue *enum1,
                          const SitCssValue *enum2)
{
  return enum1 == enum2;
}

static SitCssValue *
sit_css_value_enum_transition (SitCssValue *start,
                               SitCssValue *end,
                               guint        property_id,
                               double       progress)
{
  return NULL;
}

static void
sit_css_value_enum_print (const SitCssValue *value,
                          GString           *string)
{
  g_string_append (string, value->name);
}

/* {{{ SitBorderStyle */

static const SitCssValueClass SIT_CSS_VALUE_BORDER_STYLE = {
  "SitCssBorderStyleValue",
  sit_css_value_enum_free,
  sit_css_value_enum_compute,
  NULL,
  sit_css_value_enum_equal,
  sit_css_value_enum_transition,
  NULL,
  NULL,
  sit_css_value_enum_print
};

static SitCssValue border_style_values[] = {
  { &SIT_CSS_VALUE_BORDER_STYLE, 1, 1, 0, 0, SIT_BORDER_STYLE_NONE, "none" },
  { &SIT_CSS_VALUE_BORDER_STYLE, 1, 1, 0, 0, SIT_BORDER_STYLE_SOLID, "solid" },
  { &SIT_CSS_VALUE_BORDER_STYLE, 1, 1, 0, 0, SIT_BORDER_STYLE_INSET, "inset" },
  { &SIT_CSS_VALUE_BORDER_STYLE, 1, 1, 0, 0, SIT_BORDER_STYLE_OUTSET, "outset" },
  { &SIT_CSS_VALUE_BORDER_STYLE, 1, 1, 0, 0, SIT_BORDER_STYLE_HIDDEN, "hidden" },
  { &SIT_CSS_VALUE_BORDER_STYLE, 1, 1, 0, 0, SIT_BORDER_STYLE_DOTTED, "dotted" },
  { &SIT_CSS_VALUE_BORDER_STYLE, 1, 1, 0, 0, SIT_BORDER_STYLE_DASHED, "dashed" },
  { &SIT_CSS_VALUE_BORDER_STYLE, 1, 1, 0, 0, SIT_BORDER_STYLE_DOUBLE, "double" },
  { &SIT_CSS_VALUE_BORDER_STYLE, 1, 1, 0, 0, SIT_BORDER_STYLE_GROOVE, "groove" },
  { &SIT_CSS_VALUE_BORDER_STYLE, 1, 1, 0, 0, SIT_BORDER_STYLE_RIDGE, "ridge" }
};

SitCssValue *
_sit_css_border_style_value_new (SitBorderStyle border_style)
{
  g_return_val_if_fail (border_style < G_N_ELEMENTS (border_style_values), NULL);

  return sit_css_value_ref (&border_style_values[border_style]);
}

SitCssValue *
_sit_css_border_style_value_try_parse (SitCssParser *parser)
{
  guint i;

  g_return_val_if_fail (parser != NULL, NULL);

  for (i = 0; i < G_N_ELEMENTS (border_style_values); i++)
    {
      if (sit_css_parser_try_ident (parser, border_style_values[i].name))
        return sit_css_value_ref (&border_style_values[i]);
    }

  return NULL;
}

SitBorderStyle
_sit_css_border_style_value_get (const SitCssValue *value)
{
  g_return_val_if_fail (value->class == &SIT_CSS_VALUE_BORDER_STYLE, SIT_BORDER_STYLE_NONE);

  return value->value;
}

/* }}} */
/* {{{ SitCssBlendMode */

static const SitCssValueClass SIT_CSS_VALUE_BLEND_MODE = {
  "SitCssBlendModeValue",
  sit_css_value_enum_free,
  sit_css_value_enum_compute,
  NULL,
  sit_css_value_enum_equal,
  sit_css_value_enum_transition,
  NULL,
  NULL,
  sit_css_value_enum_print
};

static SitCssValue blend_mode_values[] = {
  { &SIT_CSS_VALUE_BLEND_MODE, 1, 1, 0, 0, SIT_BLEND_MODE_DEFAULT, "normal" },
  { &SIT_CSS_VALUE_BLEND_MODE, 1, 1, 0, 0, SIT_BLEND_MODE_MULTIPLY, "multiply" },
  { &SIT_CSS_VALUE_BLEND_MODE, 1, 1, 0, 0, SIT_BLEND_MODE_SCREEN, "screen" },
  { &SIT_CSS_VALUE_BLEND_MODE, 1, 1, 0, 0, SIT_BLEND_MODE_OVERLAY, "overlay" },
  { &SIT_CSS_VALUE_BLEND_MODE, 1, 1, 0, 0, SIT_BLEND_MODE_DARKEN, "darken" },
  { &SIT_CSS_VALUE_BLEND_MODE, 1, 1, 0, 0, SIT_BLEND_MODE_LIGHTEN, "lighten" },
  { &SIT_CSS_VALUE_BLEND_MODE, 1, 1, 0, 0, SIT_BLEND_MODE_COLOR_DODGE, "color-dodge" },
  { &SIT_CSS_VALUE_BLEND_MODE, 1, 1, 0, 0, SIT_BLEND_MODE_COLOR_BURN, "color-burn" },
  { &SIT_CSS_VALUE_BLEND_MODE, 1, 1, 0, 0, SIT_BLEND_MODE_HARD_LIGHT, "hard-light" },
  { &SIT_CSS_VALUE_BLEND_MODE, 1, 1, 0, 0, SIT_BLEND_MODE_SOFT_LIGHT, "soft-light" },
  { &SIT_CSS_VALUE_BLEND_MODE, 1, 1, 0, 0, SIT_BLEND_MODE_DIFFERENCE, "difference" },
  { &SIT_CSS_VALUE_BLEND_MODE, 1, 1, 0, 0, SIT_BLEND_MODE_EXCLUSION, "exclusion" },
  { &SIT_CSS_VALUE_BLEND_MODE, 1, 1, 0, 0, SIT_BLEND_MODE_COLOR, "color" },
  { &SIT_CSS_VALUE_BLEND_MODE, 1, 1, 0, 0, SIT_BLEND_MODE_HUE, "hue" },
  { &SIT_CSS_VALUE_BLEND_MODE, 1, 1, 0, 0, SIT_BLEND_MODE_SATURATION, "saturation" },
  { &SIT_CSS_VALUE_BLEND_MODE, 1, 1, 0, 0, SIT_BLEND_MODE_LUMINOSITY, "luminosity" }
};

SitCssValue *
_sit_css_blend_mode_value_new (SitBlendMode blend_mode)
{
  g_return_val_if_fail (blend_mode < G_N_ELEMENTS (blend_mode_values), NULL);

  return sit_css_value_ref (&blend_mode_values[blend_mode]);
}

SitCssValue *
_sit_css_blend_mode_value_try_parse (SitCssParser *parser)
{
  guint i;

  g_return_val_if_fail (parser != NULL, NULL);

  for (i = 0; i < G_N_ELEMENTS (blend_mode_values); i++)
    {
      if (sit_css_parser_try_ident (parser, blend_mode_values[i].name))
        return sit_css_value_ref (&blend_mode_values[i]);
    }

  return NULL;
}

SitBlendMode
_sit_css_blend_mode_value_get (const SitCssValue *value)
{
  g_return_val_if_fail (value->class == &SIT_CSS_VALUE_BLEND_MODE, SIT_BLEND_MODE_DEFAULT);

  return value->value;
}

/* }}} */
/* {{{ SitCssFontSize */

static double
get_dpi (SitCssStyle *style)
{
  return sit_css_number_value_get (style->core->dpi, 96);
}

/* XXX: Kinda bad to have that machinery here, nobody expects vital font
 * size code to appear in sitcssvalueenum.c.
 */
#define DEFAULT_FONT_SIZE_PT 10

double
sit_css_font_size_get_default_px (SitStyleProvider *provider,
                                  SitCssStyle      *style)
{
  SitSettings *settings;
  int font_size;

  settings = sit_style_provider_get_settings (provider);
  if (settings == NULL)
    return DEFAULT_FONT_SIZE_PT * get_dpi (style) / 72.0;

  font_size = sit_settings_get_font_size (settings);
  if (font_size == 0)
    return DEFAULT_FONT_SIZE_PT * get_dpi (style) / 72.0;
  else if (sit_settings_get_font_size_is_absolute (settings))
    return (double) font_size / PANGO_SCALE;
  else
    return ((double) font_size / PANGO_SCALE) * get_dpi (style) / 72.0;
}

static SitCssValue *
sit_css_value_font_size_compute (SitCssValue          *value,
                                 guint                 property_id,
                                 SitCssComputeContext *context)
{
  SitStyleProvider *provider = context->provider;
  SitCssStyle *style = context->style;
  SitCssStyle *parent_style = context->parent_style;

  double font_size;

  switch (value->value)
    {
    case SIT_CSS_FONT_SIZE_XX_SMALL:
      font_size = sit_css_font_size_get_default_px (provider, style) * 3. / 5;
      break;
    case SIT_CSS_FONT_SIZE_X_SMALL:
      font_size = sit_css_font_size_get_default_px (provider, style) * 3. / 4;
      break;
    case SIT_CSS_FONT_SIZE_SMALL:
      font_size = sit_css_font_size_get_default_px (provider, style) * 8. / 9;
      break;
    default:
      g_assert_not_reached ();
      /* fall thru */
    case SIT_CSS_FONT_SIZE_MEDIUM:
      font_size = sit_css_font_size_get_default_px (provider, style);
      break;
    case SIT_CSS_FONT_SIZE_LARGE:
      font_size = sit_css_font_size_get_default_px (provider, style) * 6. / 5;
      break;
    case SIT_CSS_FONT_SIZE_X_LARGE:
      font_size = sit_css_font_size_get_default_px (provider, style) * 3. / 2;
      break;
    case SIT_CSS_FONT_SIZE_XX_LARGE:
      font_size = sit_css_font_size_get_default_px (provider, style) * 2;
      break;
    case SIT_CSS_FONT_SIZE_SMALLER:
      if (parent_style)
        font_size = sit_css_number_value_get (parent_style->core->font_size, 100);
      else
        font_size = sit_css_font_size_get_default_px (provider, style);
      /* This is what WebKit does... */
      font_size /= 1.2;
      break;
    case SIT_CSS_FONT_SIZE_LARGER:
      if (parent_style)
        font_size = sit_css_number_value_get (parent_style->core->font_size, 100);
      else
        font_size = sit_css_font_size_get_default_px (provider, style);
      /* This is what WebKit does... */
      font_size *= 1.2;
      break;
  }

  return sit_css_number_value_new (font_size, SIT_CSS_PX);
}

static const SitCssValueClass SIT_CSS_VALUE_FONT_SIZE = {
  "SitCssFontSizeValue",
  sit_css_value_enum_free,
  sit_css_value_font_size_compute,
  NULL,
  sit_css_value_enum_equal,
  sit_css_value_enum_transition,
  NULL,
  NULL,
  sit_css_value_enum_print
};

static SitCssValue font_size_values[] = {
  { &SIT_CSS_VALUE_FONT_SIZE, 1, 0, 0, 0, SIT_CSS_FONT_SIZE_SMALLER, "smaller" },
  { &SIT_CSS_VALUE_FONT_SIZE, 1, 0, 0, 0, SIT_CSS_FONT_SIZE_LARGER, "larger" },
  { &SIT_CSS_VALUE_FONT_SIZE, 1, 0, 0, 0, SIT_CSS_FONT_SIZE_XX_SMALL, "xx-small" },
  { &SIT_CSS_VALUE_FONT_SIZE, 1, 0, 0, 0, SIT_CSS_FONT_SIZE_X_SMALL, "x-small" },
  { &SIT_CSS_VALUE_FONT_SIZE, 1, 0, 0, 0, SIT_CSS_FONT_SIZE_SMALL, "small" },
  { &SIT_CSS_VALUE_FONT_SIZE, 1, 0, 0, 0, SIT_CSS_FONT_SIZE_MEDIUM, "medium" },
  { &SIT_CSS_VALUE_FONT_SIZE, 1, 0, 0, 0, SIT_CSS_FONT_SIZE_LARGE, "large" },
  { &SIT_CSS_VALUE_FONT_SIZE, 1, 0, 0, 0, SIT_CSS_FONT_SIZE_X_LARGE, "x-large" },
  { &SIT_CSS_VALUE_FONT_SIZE, 1, 0, 0, 0, SIT_CSS_FONT_SIZE_XX_LARGE, "xx-large" }
};

SitCssValue *
_sit_css_font_size_value_new (SitCssFontSize font_size)
{
  g_return_val_if_fail (font_size < G_N_ELEMENTS (font_size_values), NULL);

  return sit_css_value_ref (&font_size_values[font_size]);
}

SitCssValue *
_sit_css_font_size_value_try_parse (SitCssParser *parser)
{
  guint i;

  g_return_val_if_fail (parser != NULL, NULL);

  for (i = 0; i < G_N_ELEMENTS (font_size_values); i++)
    {
      if (sit_css_parser_try_ident (parser, font_size_values[i].name))
        return sit_css_value_ref (&font_size_values[i]);
    }

  return NULL;
}

SitCssFontSize
_sit_css_font_size_value_get (const SitCssValue *value)
{
  g_return_val_if_fail (value->class == &SIT_CSS_VALUE_FONT_SIZE, SIT_CSS_FONT_SIZE_MEDIUM);

  return value->value;
}

/* }}} */
/* {{{ PangoStyle */

static const SitCssValueClass SIT_CSS_VALUE_FONT_STYLE = {
  "SitCssFontStyleValue",
  sit_css_value_enum_free,
  sit_css_value_enum_compute,
  NULL,
  sit_css_value_enum_equal,
  sit_css_value_enum_transition,
  NULL,
  NULL,
  sit_css_value_enum_print
};

static SitCssValue font_style_values[] = {
  { &SIT_CSS_VALUE_FONT_STYLE, 1, 1, 0, 0, PANGO_STYLE_NORMAL, "normal" },
  { &SIT_CSS_VALUE_FONT_STYLE, 1, 1, 0, 0, PANGO_STYLE_OBLIQUE, "oblique" },
  { &SIT_CSS_VALUE_FONT_STYLE, 1, 1, 0, 0, PANGO_STYLE_ITALIC, "italic" }
};

SitCssValue *
_sit_css_font_style_value_new (PangoStyle font_style)
{
  g_return_val_if_fail (font_style < G_N_ELEMENTS (font_style_values), NULL);

  return sit_css_value_ref (&font_style_values[font_style]);
}

SitCssValue *
_sit_css_font_style_value_try_parse (SitCssParser *parser)
{
  guint i;

  g_return_val_if_fail (parser != NULL, NULL);

  for (i = 0; i < G_N_ELEMENTS (font_style_values); i++)
    {
      if (sit_css_parser_try_ident (parser, font_style_values[i].name))
        return sit_css_value_ref (&font_style_values[i]);
    }

  return NULL;
}

PangoStyle
_sit_css_font_style_value_get (const SitCssValue *value)
{
  g_return_val_if_fail (value->class == &SIT_CSS_VALUE_FONT_STYLE, PANGO_STYLE_NORMAL);

  return value->value;
}

/* }}} */
/* {{{ PangoWeight */

#define BOLDER -1
#define LIGHTER -2

static SitCssValue *
sit_css_value_font_weight_compute (SitCssValue          *value,
                                   guint                 property_id,
                                   SitCssComputeContext *context)
{
  PangoWeight new_weight;
  int parent_value;

  if (value->value >= 0)
    return sit_css_value_ref (value);

  if (context->parent_style)
    parent_value = sit_css_number_value_get (context->parent_style->font->font_weight, 100);
  else
    parent_value = 400;

  if (value->value == BOLDER)
    {
      if (parent_value < 350)
        new_weight = 400;
      else if (parent_value < 550)
        new_weight = 700;
      else
        new_weight = 900;
    }
  else if (value->value == LIGHTER)
    {
      if (parent_value > 750)
        new_weight = 700;
      else if (parent_value > 550)
        new_weight = 400;
      else
        new_weight = 100;
    }
  else
    {
      g_assert_not_reached ();
      new_weight = PANGO_WEIGHT_NORMAL;
    }

  return sit_css_number_value_new (new_weight, SIT_CSS_NUMBER);
}

static const SitCssValueClass SIT_CSS_VALUE_FONT_WEIGHT = {
  "SitCssFontWeightValue",
  sit_css_value_enum_free,
  sit_css_value_font_weight_compute,
  NULL,
  sit_css_value_enum_equal,
  NULL,
  NULL,
  NULL,
  sit_css_value_enum_print
};

static SitCssValue font_weight_values[] = {
  { &SIT_CSS_VALUE_FONT_WEIGHT, 1, 0, 0, 0, BOLDER, "bolder" },
  { &SIT_CSS_VALUE_FONT_WEIGHT, 1, 0, 0, 0, LIGHTER, "lighter" },
};

SitCssValue *
sit_css_font_weight_value_try_parse (SitCssParser *parser)
{
  guint i;

  g_return_val_if_fail (parser != NULL, NULL);

  for (i = 0; i < G_N_ELEMENTS (font_weight_values); i++)
    {
      if (sit_css_parser_try_ident (parser, font_weight_values[i].name))
        return sit_css_value_ref (&font_weight_values[i]);
    }

  if (sit_css_parser_try_ident (parser, "normal"))
    return sit_css_number_value_new (PANGO_WEIGHT_NORMAL, SIT_CSS_NUMBER);
  if (sit_css_parser_try_ident (parser, "bold"))
    return sit_css_number_value_new (PANGO_WEIGHT_BOLD, SIT_CSS_NUMBER);

  return NULL;
}

PangoWeight
sit_css_font_weight_value_get (const SitCssValue *value)
{
  g_return_val_if_fail (value->class == &SIT_CSS_VALUE_FONT_WEIGHT, PANGO_WEIGHT_NORMAL);

  return value->value;
}

#undef BOLDER
#undef LIGHTER

/* }}} */
/* {{{ PangoStretch */

static const SitCssValueClass SIT_CSS_VALUE_FONT_STRETCH = {
  "SitCssFontStretchValue",
  sit_css_value_enum_free,
  sit_css_value_enum_compute,
  NULL,
  sit_css_value_enum_equal,
  sit_css_value_enum_transition,
  NULL,
  NULL,
  sit_css_value_enum_print
};

static SitCssValue font_stretch_values[] = {
  { &SIT_CSS_VALUE_FONT_STRETCH, 1, 1, 0, 0, PANGO_STRETCH_ULTRA_CONDENSED, "ultra-condensed" },
  { &SIT_CSS_VALUE_FONT_STRETCH, 1, 1, 0, 0, PANGO_STRETCH_EXTRA_CONDENSED, "extra-condensed" },
  { &SIT_CSS_VALUE_FONT_STRETCH, 1, 1, 0, 0, PANGO_STRETCH_CONDENSED, "condensed" },
  { &SIT_CSS_VALUE_FONT_STRETCH, 1, 1, 0, 0, PANGO_STRETCH_SEMI_CONDENSED, "semi-condensed" },
  { &SIT_CSS_VALUE_FONT_STRETCH, 1, 1, 0, 0, PANGO_STRETCH_NORMAL, "normal" },
  { &SIT_CSS_VALUE_FONT_STRETCH, 1, 1, 0, 0, PANGO_STRETCH_SEMI_EXPANDED, "semi-expanded" },
  { &SIT_CSS_VALUE_FONT_STRETCH, 1, 1, 0, 0, PANGO_STRETCH_EXPANDED, "expanded" },
  { &SIT_CSS_VALUE_FONT_STRETCH, 1, 1, 0, 0, PANGO_STRETCH_EXTRA_EXPANDED, "extra-expanded" },
  { &SIT_CSS_VALUE_FONT_STRETCH, 1, 1, 0, 0, PANGO_STRETCH_ULTRA_EXPANDED, "ultra-expanded" },
};

SitCssValue *
_sit_css_font_stretch_value_new (PangoStretch font_stretch)
{
  g_return_val_if_fail (font_stretch < G_N_ELEMENTS (font_stretch_values), NULL);

  return sit_css_value_ref (&font_stretch_values[font_stretch]);
}

SitCssValue *
_sit_css_font_stretch_value_try_parse (SitCssParser *parser)
{
  guint i;

  g_return_val_if_fail (parser != NULL, NULL);

  for (i = 0; i < G_N_ELEMENTS (font_stretch_values); i++)
    {
      if (sit_css_parser_try_ident (parser, font_stretch_values[i].name))
        return sit_css_value_ref (&font_stretch_values[i]);
    }

  return NULL;
}

PangoStretch
_sit_css_font_stretch_value_get (const SitCssValue *value)
{
  g_return_val_if_fail (value->class == &SIT_CSS_VALUE_FONT_STRETCH, PANGO_STRETCH_NORMAL);

  return value->value;
}

/* }}} */
/* {{{ SitTextDecorationStyle */

static const SitCssValueClass SIT_CSS_VALUE_TEXT_DECORATION_STYLE = {
  "SitCssTextDecorationStyleValue",
  sit_css_value_enum_free,
  sit_css_value_enum_compute,
  NULL,
  sit_css_value_enum_equal,
  sit_css_value_enum_transition,
  NULL,
  NULL,
  sit_css_value_enum_print
};

static SitCssValue text_decoration_style_values[] = {
  { &SIT_CSS_VALUE_TEXT_DECORATION_STYLE, 1, 1, 0, 0, SIT_CSS_TEXT_DECORATION_STYLE_SOLID, "solid" },
  { &SIT_CSS_VALUE_TEXT_DECORATION_STYLE, 1, 1, 0, 0, SIT_CSS_TEXT_DECORATION_STYLE_DOUBLE, "double" },
  { &SIT_CSS_VALUE_TEXT_DECORATION_STYLE, 1, 1, 0, 0, SIT_CSS_TEXT_DECORATION_STYLE_WAVY, "wavy" },
};

SitCssValue *
_sit_css_text_decoration_style_value_new (SitTextDecorationStyle style)
{
  g_return_val_if_fail (style < G_N_ELEMENTS (text_decoration_style_values), NULL);

  return sit_css_value_ref (&text_decoration_style_values[style]);
}

SitCssValue *
_sit_css_text_decoration_style_value_try_parse (SitCssParser *parser)
{
  guint i;

  g_return_val_if_fail (parser != NULL, NULL);

  for (i = 0; i < G_N_ELEMENTS (text_decoration_style_values); i++)
    {
      if (sit_css_parser_try_ident (parser, text_decoration_style_values[i].name))
        return sit_css_value_ref (&text_decoration_style_values[i]);
    }

  return NULL;
}

SitTextDecorationStyle
_sit_css_text_decoration_style_value_get (const SitCssValue *value)
{
  g_return_val_if_fail (value->class == &SIT_CSS_VALUE_TEXT_DECORATION_STYLE, SIT_CSS_TEXT_DECORATION_STYLE_SOLID);

  return value->value;
}

/* }}} */
/* {{{ SitCssArea */

static const SitCssValueClass SIT_CSS_VALUE_AREA = {
  "SitCssAreaValue",
  sit_css_value_enum_free,
  sit_css_value_enum_compute,
  NULL,
  sit_css_value_enum_equal,
  sit_css_value_enum_transition,
  NULL,
  NULL,
  sit_css_value_enum_print
};

static SitCssValue area_values[] = {
  { &SIT_CSS_VALUE_AREA, 1, 1, 0, 0, SIT_CSS_AREA_BORDER_BOX, "border-box" },
  { &SIT_CSS_VALUE_AREA, 1, 1, 0, 0, SIT_CSS_AREA_PADDING_BOX, "padding-box" },
  { &SIT_CSS_VALUE_AREA, 1, 1, 0, 0, SIT_CSS_AREA_CONTENT_BOX, "content-box" }
};

SitCssValue *
_sit_css_area_value_new (SitCssArea area)
{
  guint i;

  for (i = 0; i < G_N_ELEMENTS (area_values); i++)
    {
      if (area_values[i].value == area)
        return sit_css_value_ref (&area_values[i]);
    }

  g_return_val_if_reached (NULL);
}

SitCssValue *
_sit_css_area_value_try_parse (SitCssParser *parser)
{
  guint i;

  g_return_val_if_fail (parser != NULL, NULL);

  for (i = 0; i < G_N_ELEMENTS (area_values); i++)
    {
      if (sit_css_parser_try_ident (parser, area_values[i].name))
        return sit_css_value_ref (&area_values[i]);
    }

  return NULL;
}

SitCssArea
_sit_css_area_value_get (const SitCssValue *value)
{
  g_return_val_if_fail (value->class == &SIT_CSS_VALUE_AREA, SIT_CSS_AREA_BORDER_BOX);

  return value->value;
}

/* }}} */
/* {{{ SitCssDirection */

static const SitCssValueClass SIT_CSS_VALUE_DIRECTION = {
  "SitCssDirectionValue",
  sit_css_value_enum_free,
  sit_css_value_enum_compute,
  NULL,
  sit_css_value_enum_equal,
  sit_css_value_enum_transition,
  NULL,
  NULL,
  sit_css_value_enum_print
};

static SitCssValue direction_values[] = {
  { &SIT_CSS_VALUE_DIRECTION, 1, 1, 0, 0, SIT_CSS_DIRECTION_NORMAL, "normal" },
  { &SIT_CSS_VALUE_DIRECTION, 1, 1, 0, 0, SIT_CSS_DIRECTION_REVERSE, "reverse" },
  { &SIT_CSS_VALUE_DIRECTION, 1, 1, 0, 0, SIT_CSS_DIRECTION_ALTERNATE, "alternate" },
  { &SIT_CSS_VALUE_DIRECTION, 1, 1, 0, 0, SIT_CSS_DIRECTION_ALTERNATE_REVERSE, "alternate-reverse" }
};

SitCssValue *
_sit_css_direction_value_new (SitCssDirection direction)
{
  guint i;

  for (i = 0; i < G_N_ELEMENTS (direction_values); i++)
    {
      if (direction_values[i].value == direction)
        return sit_css_value_ref (&direction_values[i]);
    }

  g_return_val_if_reached (NULL);
}

SitCssValue *
_sit_css_direction_value_try_parse (SitCssParser *parser)
{
  int i;

  g_return_val_if_fail (parser != NULL, NULL);

  /* need to parse backwards here, otherwise "alternate" will also match "alternate-reverse".
   * Our parser rocks!
   */
  for (i = G_N_ELEMENTS (direction_values) - 1; i >= 0; i--)
    {
      if (sit_css_parser_try_ident (parser, direction_values[i].name))
        return sit_css_value_ref (&direction_values[i]);
    }

  return NULL;
}

SitCssDirection
_sit_css_direction_value_get (const SitCssValue *value)
{
  g_return_val_if_fail (value->class == &SIT_CSS_VALUE_DIRECTION, SIT_CSS_DIRECTION_NORMAL);

  return value->value;
}

/* }}} */
/* {{{ SitCssPlayState */

static const SitCssValueClass SIT_CSS_VALUE_PLAY_STATE = {
  "SitCssPlayStateValue",
  sit_css_value_enum_free,
  sit_css_value_enum_compute,
  NULL,
  sit_css_value_enum_equal,
  sit_css_value_enum_transition,
  NULL,
  NULL,
  sit_css_value_enum_print
};

static SitCssValue play_state_values[] = {
  { &SIT_CSS_VALUE_PLAY_STATE, 1, 1, 0, 0, SIT_CSS_PLAY_STATE_RUNNING, "running" },
  { &SIT_CSS_VALUE_PLAY_STATE, 1, 1, 0, 0, SIT_CSS_PLAY_STATE_PAUSED, "paused" }
};

SitCssValue *
_sit_css_play_state_value_new (SitCssPlayState play_state)
{
  guint i;

  for (i = 0; i < G_N_ELEMENTS (play_state_values); i++)
    {
      if (play_state_values[i].value == play_state)
        return sit_css_value_ref (&play_state_values[i]);
    }

  g_return_val_if_reached (NULL);
}

SitCssValue *
_sit_css_play_state_value_try_parse (SitCssParser *parser)
{
  guint i;

  g_return_val_if_fail (parser != NULL, NULL);

  for (i = 0; i < G_N_ELEMENTS (play_state_values); i++)
    {
      if (sit_css_parser_try_ident (parser, play_state_values[i].name))
        return sit_css_value_ref (&play_state_values[i]);
    }

  return NULL;
}

SitCssPlayState
_sit_css_play_state_value_get (const SitCssValue *value)
{
  g_return_val_if_fail (value->class == &SIT_CSS_VALUE_PLAY_STATE, SIT_CSS_PLAY_STATE_RUNNING);

  return value->value;
}

/* }}} */
/* {{{ SitCssFillMode */

static const SitCssValueClass SIT_CSS_VALUE_FILL_MODE = {
  "SitCssFillModeValue",
  sit_css_value_enum_free,
  sit_css_value_enum_compute,
  NULL,
  sit_css_value_enum_equal,
  sit_css_value_enum_transition,
  NULL,
  NULL,
  sit_css_value_enum_print
};

static SitCssValue fill_mode_values[] = {
  { &SIT_CSS_VALUE_FILL_MODE, 1, 1, 0, 0, SIT_CSS_FILL_NONE, "none" },
  { &SIT_CSS_VALUE_FILL_MODE, 1, 1, 0, 0, SIT_CSS_FILL_FORWARDS, "forwards" },
  { &SIT_CSS_VALUE_FILL_MODE, 1, 1, 0, 0, SIT_CSS_FILL_BACKWARDS, "backwards" },
  { &SIT_CSS_VALUE_FILL_MODE, 1, 1, 0, 0, SIT_CSS_FILL_BOTH, "both" }
};

SitCssValue *
_sit_css_fill_mode_value_new (SitCssFillMode fill_mode)
{
  guint i;

  for (i = 0; i < G_N_ELEMENTS (fill_mode_values); i++)
    {
      if (fill_mode_values[i].value == fill_mode)
        return sit_css_value_ref (&fill_mode_values[i]);
    }

  g_return_val_if_reached (NULL);
}

SitCssValue *
_sit_css_fill_mode_value_try_parse (SitCssParser *parser)
{
  guint i;

  g_return_val_if_fail (parser != NULL, NULL);

  for (i = 0; i < G_N_ELEMENTS (fill_mode_values); i++)
    {
      if (sit_css_parser_try_ident (parser, fill_mode_values[i].name))
        return sit_css_value_ref (&fill_mode_values[i]);
    }

  return NULL;
}

SitCssFillMode
_sit_css_fill_mode_value_get (const SitCssValue *value)
{
  g_return_val_if_fail (value->class == &SIT_CSS_VALUE_FILL_MODE, SIT_CSS_FILL_NONE);

  return value->value;
}

/* }}} */
/* {{{ SitCssIconStyle */

static const SitCssValueClass SIT_CSS_VALUE_ICON_STYLE = {
  "SitCssIconStyleValue",
  sit_css_value_enum_free,
  sit_css_value_enum_compute,
  NULL,
  sit_css_value_enum_equal,
  sit_css_value_enum_transition,
  NULL,
  NULL,
  sit_css_value_enum_print
};

static SitCssValue icon_style_values[] = {
  { &SIT_CSS_VALUE_ICON_STYLE, 1, 1, 0, 0, SIT_CSS_ICON_STYLE_REQUESTED, "requested" },
  { &SIT_CSS_VALUE_ICON_STYLE, 1, 1, 0, 0, SIT_CSS_ICON_STYLE_REGULAR, "regular" },
  { &SIT_CSS_VALUE_ICON_STYLE, 1, 1, 0, 0, SIT_CSS_ICON_STYLE_SYMBOLIC, "symbolic" }
};

SitCssValue *
_sit_css_icon_style_value_new (SitCssIconStyle icon_style)
{
  guint i;

  for (i = 0; i < G_N_ELEMENTS (icon_style_values); i++)
    {
      if (icon_style_values[i].value == icon_style)
        return sit_css_value_ref (&icon_style_values[i]);
    }

  g_return_val_if_reached (NULL);
}

SitCssValue *
_sit_css_icon_style_value_try_parse (SitCssParser *parser)
{
  guint i;

  g_return_val_if_fail (parser != NULL, NULL);

  for (i = 0; i < G_N_ELEMENTS (icon_style_values); i++)
    {
      if (sit_css_parser_try_ident (parser, icon_style_values[i].name))
        return sit_css_value_ref (&icon_style_values[i]);
    }

  return NULL;
}

SitCssIconStyle
_sit_css_icon_style_value_get (const SitCssValue *value)
{
  g_return_val_if_fail (value->class == &SIT_CSS_VALUE_ICON_STYLE, SIT_CSS_ICON_STYLE_REQUESTED);

  return value->value;
}

/* }}} */
/* {{{ SitCssFontKerning */

static const SitCssValueClass SIT_CSS_VALUE_FONT_KERNING = {
  "SitCssFontKerningValue",
  sit_css_value_enum_free,
  sit_css_value_enum_compute,
  NULL,
  sit_css_value_enum_equal,
  sit_css_value_enum_transition,
  NULL,
  NULL,
  sit_css_value_enum_print
};

static SitCssValue font_kerning_values[] = {
  { &SIT_CSS_VALUE_FONT_KERNING, 1, 1, 0, 0, SIT_CSS_FONT_KERNING_AUTO, "auto" },
  { &SIT_CSS_VALUE_FONT_KERNING, 1, 1, 0, 0, SIT_CSS_FONT_KERNING_NORMAL, "normal" },
  { &SIT_CSS_VALUE_FONT_KERNING, 1, 1, 0, 0, SIT_CSS_FONT_KERNING_NONE, "none" }
};

SitCssValue *
_sit_css_font_kerning_value_new (SitCssFontKerning kerning)
{
  guint i;

  for (i = 0; i < G_N_ELEMENTS (font_kerning_values); i++)
    {
      if (font_kerning_values[i].value == kerning)
        return sit_css_value_ref (&font_kerning_values[i]);
    }

  g_return_val_if_reached (NULL);
}

SitCssValue *
_sit_css_font_kerning_value_try_parse (SitCssParser *parser)
{
  guint i;

  g_return_val_if_fail (parser != NULL, NULL);

  for (i = 0; i < G_N_ELEMENTS (font_kerning_values); i++)
    {
      if (sit_css_parser_try_ident (parser, font_kerning_values[i].name))
        return sit_css_value_ref (&font_kerning_values[i]);
    }

  return NULL;
}

SitCssFontKerning
_sit_css_font_kerning_value_get (const SitCssValue *value)
{
  g_return_val_if_fail (value->class == &SIT_CSS_VALUE_FONT_KERNING, SIT_CSS_FONT_KERNING_AUTO);

  return value->value;
}

/* }}} */
/* {{{ SitCssFontVariantPos */

static const SitCssValueClass SIT_CSS_VALUE_FONT_VARIANT_POSITION = {
  "SitCssFontVariationPositionValue",
  sit_css_value_enum_free,
  sit_css_value_enum_compute,
  NULL,
  sit_css_value_enum_equal,
  sit_css_value_enum_transition,
  NULL,
  NULL,
  sit_css_value_enum_print
};

static SitCssValue font_variant_position_values[] = {
  { &SIT_CSS_VALUE_FONT_VARIANT_POSITION, 1, 1, 0, 0, SIT_CSS_FONT_VARIANT_POSITION_NORMAL, "normal" },
  { &SIT_CSS_VALUE_FONT_VARIANT_POSITION, 1, 1, 0, 0, SIT_CSS_FONT_VARIANT_POSITION_SUB, "sub" },
  { &SIT_CSS_VALUE_FONT_VARIANT_POSITION, 1, 1, 0, 0, SIT_CSS_FONT_VARIANT_POSITION_SUPER, "super" }
};

SitCssValue *
_sit_css_font_variant_position_value_new (SitCssFontVariantPosition position)
{
  guint i;

  for (i = 0; i < G_N_ELEMENTS (font_variant_position_values); i++)
    {
      if (font_variant_position_values[i].value == position)
        return sit_css_value_ref (&font_variant_position_values[i]);
    }

  g_return_val_if_reached (NULL);
}

SitCssValue *
_sit_css_font_variant_position_value_try_parse (SitCssParser *parser)
{
  guint i;

  g_return_val_if_fail (parser != NULL, NULL);

  for (i = 0; i < G_N_ELEMENTS (font_variant_position_values); i++)
    {
      if (sit_css_parser_try_ident (parser, font_variant_position_values[i].name))
        return sit_css_value_ref (&font_variant_position_values[i]);
    }

  return NULL;
}

SitCssFontVariantPosition
_sit_css_font_variant_position_value_get (const SitCssValue *value)
{
  g_return_val_if_fail (value->class == &SIT_CSS_VALUE_FONT_VARIANT_POSITION, SIT_CSS_FONT_VARIANT_POSITION_NORMAL);

  return value->value;
}

/* }}} */
/* {{{ SitCssFontVariantCaps */

static const SitCssValueClass SIT_CSS_VALUE_FONT_VARIANT_CAPS = {
  "SitCssFontVariantCapsValue",
  sit_css_value_enum_free,
  sit_css_value_enum_compute,
  NULL,
  sit_css_value_enum_equal,
  sit_css_value_enum_transition,
  NULL,
  NULL,
  sit_css_value_enum_print
};

static SitCssValue font_variant_caps_values[] = {
  { &SIT_CSS_VALUE_FONT_VARIANT_CAPS, 1, 1, 0, 0, SIT_CSS_FONT_VARIANT_CAPS_NORMAL, "normal" },
  { &SIT_CSS_VALUE_FONT_VARIANT_CAPS, 1, 1, 0, 0, SIT_CSS_FONT_VARIANT_CAPS_SMALL_CAPS, "small-caps" },
  { &SIT_CSS_VALUE_FONT_VARIANT_CAPS, 1, 1, 0, 0, SIT_CSS_FONT_VARIANT_CAPS_ALL_SMALL_CAPS, "all-small-caps" },
  { &SIT_CSS_VALUE_FONT_VARIANT_CAPS, 1, 1, 0, 0, SIT_CSS_FONT_VARIANT_CAPS_PETITE_CAPS, "petite-caps" },
  { &SIT_CSS_VALUE_FONT_VARIANT_CAPS, 1, 1, 0, 0, SIT_CSS_FONT_VARIANT_CAPS_ALL_PETITE_CAPS, "all-petite-caps" },
  { &SIT_CSS_VALUE_FONT_VARIANT_CAPS, 1, 1, 0, 0, SIT_CSS_FONT_VARIANT_CAPS_UNICASE, "unicase" },
  { &SIT_CSS_VALUE_FONT_VARIANT_CAPS, 1, 1, 0, 0, SIT_CSS_FONT_VARIANT_CAPS_TITLING_CAPS, "titling-caps" }
};

SitCssValue *
_sit_css_font_variant_caps_value_new (SitCssFontVariantCaps caps)
{
  guint i;

  for (i = 0; i < G_N_ELEMENTS (font_variant_caps_values); i++)
    {
      if (font_variant_caps_values[i].value == caps)
        return sit_css_value_ref (&font_variant_caps_values[i]);
    }

  g_return_val_if_reached (NULL);
}

SitCssValue *
_sit_css_font_variant_caps_value_try_parse (SitCssParser *parser)
{
  guint i;

  g_return_val_if_fail (parser != NULL, NULL);

  for (i = 0; i < G_N_ELEMENTS (font_variant_caps_values); i++)
    {
      if (sit_css_parser_try_ident (parser, font_variant_caps_values[i].name))
        return sit_css_value_ref (&font_variant_caps_values[i]);
    }

  return NULL;
}

SitCssFontVariantCaps
_sit_css_font_variant_caps_value_get (const SitCssValue *value)
{
  g_return_val_if_fail (value->class == &SIT_CSS_VALUE_FONT_VARIANT_CAPS, SIT_CSS_FONT_VARIANT_CAPS_NORMAL);

  return value->value;
}

/* }}} */
/* {{{ SitCssFontVariantAlternate */

static const SitCssValueClass SIT_CSS_VALUE_FONT_VARIANT_ALTERNATE = {
  "SitCssFontVariantAlternateValue",
  sit_css_value_enum_free,
  sit_css_value_enum_compute,
  NULL,
  sit_css_value_enum_equal,
  sit_css_value_enum_transition,
  NULL,
  NULL,
  sit_css_value_enum_print
};

static SitCssValue font_variant_alternate_values[] = {
  { &SIT_CSS_VALUE_FONT_VARIANT_ALTERNATE, 1, 1, 0, 0, SIT_CSS_FONT_VARIANT_ALTERNATE_NORMAL, "normal" },
  { &SIT_CSS_VALUE_FONT_VARIANT_ALTERNATE, 1, 1, 0, 0, SIT_CSS_FONT_VARIANT_ALTERNATE_HISTORICAL_FORMS, "historical-forms" }
};

SitCssValue *
_sit_css_font_variant_alternate_value_new (SitCssFontVariantAlternate alternate)
{
  guint i;

  for (i = 0; i < G_N_ELEMENTS (font_variant_alternate_values); i++)
    {
      if (font_variant_alternate_values[i].value == alternate)
        return sit_css_value_ref (&font_variant_alternate_values[i]);
    }

  g_return_val_if_reached (NULL);
}

SitCssValue *
_sit_css_font_variant_alternate_value_try_parse (SitCssParser *parser)
{
  guint i;

  g_return_val_if_fail (parser != NULL, NULL);

  for (i = 0; i < G_N_ELEMENTS (font_variant_alternate_values); i++)
    {
      if (sit_css_parser_try_ident (parser, font_variant_alternate_values[i].name))
        return sit_css_value_ref (&font_variant_alternate_values[i]);
    }

  return NULL;
}

SitCssFontVariantAlternate
_sit_css_font_variant_alternate_value_get (const SitCssValue *value)
{
  g_return_val_if_fail (value->class == &SIT_CSS_VALUE_FONT_VARIANT_ALTERNATE, SIT_CSS_FONT_VARIANT_ALTERNATE_NORMAL);

  return value->value;
}

/* below are flags, which are handle a bit differently. We allocate values dynamically,
 * and we parse one bit at a time, while allowing for detection of invalid combinations.
 */

typedef struct {
  int value;
  const char *name;
} FlagsValue;

static gboolean
sit_css_value_flags_equal (const SitCssValue *enum1,
                           const SitCssValue *enum2)
{
  return enum1->value == enum2->value;
}

static void
sit_css_value_flags_print (const FlagsValue  *values,
                           guint              n_values,
                           const SitCssValue *value,
                           GString           *string)
{
  guint i;
  const char *sep = "";

  for (i = 0; i < n_values; i++)
    {
      if (value->value & values[i].value)
        {
          g_string_append (string, sep);
          g_string_append (string, values[i].name);
          sep = " ";
        }
    }
}

/* }}} */
/* {{{ SitTextDecorationLine */

static FlagsValue text_decoration_line_values[] = {
  { SIT_CSS_TEXT_DECORATION_LINE_NONE, "none" },
  { SIT_CSS_TEXT_DECORATION_LINE_UNDERLINE, "underline" },
  { SIT_CSS_TEXT_DECORATION_LINE_OVERLINE, "overline" },
  { SIT_CSS_TEXT_DECORATION_LINE_LINE_THROUGH, "line-through" },
};

static void
sit_css_text_decoration_line_value_print (const SitCssValue *value,
                                          GString           *string)
{
  sit_css_value_flags_print (text_decoration_line_values,
                             G_N_ELEMENTS (text_decoration_line_values),
                             value, string);
}

static const SitCssValueClass SIT_CSS_VALUE_TEXT_DECORATION_LINE = {
  "SitCssTextDecorationLine",
  sit_css_value_enum_free,
  sit_css_value_enum_compute,
  NULL,
  sit_css_value_flags_equal,
  sit_css_value_enum_transition,
  NULL,
  NULL,
  sit_css_text_decoration_line_value_print
};

static gboolean
text_decoration_line_is_valid (SitTextDecorationLine line)
{
  if ((line & SIT_CSS_TEXT_DECORATION_LINE_NONE) &&
      (line != SIT_CSS_TEXT_DECORATION_LINE_NONE))
    return FALSE;

  return TRUE;
}

SitCssValue *
_sit_css_text_decoration_line_value_new (SitTextDecorationLine line)
{
  SitCssValue *value;

  if (!text_decoration_line_is_valid (line))
    return NULL;

  value = sit_css_value_new (SitCssValue, &SIT_CSS_VALUE_TEXT_DECORATION_LINE);
  value->value = line;
  value->name = NULL;
  value->is_computed = TRUE;

  return value;
}

SitTextDecorationLine
_sit_css_text_decoration_line_try_parse_one (SitCssParser          *parser,
                                             SitTextDecorationLine  base)
{
  guint i;
  SitTextDecorationLine value = 0;

  g_return_val_if_fail (parser != NULL, 0);

  for (i = 0; i < G_N_ELEMENTS (text_decoration_line_values); i++)
    {
      if (sit_css_parser_try_ident (parser, text_decoration_line_values[i].name))
        {
          value = text_decoration_line_values[i].value;
          break;
        }
    }

  if (value == 0)
    return base; /* not parsing this value */

  if ((base | value) == base)
    return 0; /* repeated value */

  if (!text_decoration_line_is_valid (base | value))
    return 0; /* bad combination */

  return base | value;
}

SitTextDecorationLine
_sit_css_text_decoration_line_value_get (const SitCssValue *value)
{
  g_return_val_if_fail (value->class == &SIT_CSS_VALUE_TEXT_DECORATION_LINE, SIT_CSS_TEXT_DECORATION_LINE_NONE);

  return value->value;
}

/* }}} */
/* {{{ SitCssFontVariantLigature */

static FlagsValue font_variant_ligature_values[] = {
  { SIT_CSS_FONT_VARIANT_LIGATURE_NORMAL, "normal" },
  { SIT_CSS_FONT_VARIANT_LIGATURE_NONE, "none" },
  { SIT_CSS_FONT_VARIANT_LIGATURE_COMMON_LIGATURES, "common-ligatures" },
  { SIT_CSS_FONT_VARIANT_LIGATURE_NO_COMMON_LIGATURES, "no-common-ligatures" },
  { SIT_CSS_FONT_VARIANT_LIGATURE_DISCRETIONARY_LIGATURES, "discretionary-ligatures" },
  { SIT_CSS_FONT_VARIANT_LIGATURE_NO_DISCRETIONARY_LIGATURES, "no-discretionary-ligatures" },
  { SIT_CSS_FONT_VARIANT_LIGATURE_HISTORICAL_LIGATURES, "historical-ligatures" },
  { SIT_CSS_FONT_VARIANT_LIGATURE_NO_HISTORICAL_LIGATURES, "no-historical-ligatures" },
  { SIT_CSS_FONT_VARIANT_LIGATURE_CONTEXTUAL, "contextual" },
  { SIT_CSS_FONT_VARIANT_LIGATURE_NO_CONTEXTUAL, "no-contextual" }
};

static void
sit_css_font_variant_ligature_value_print (const SitCssValue *value,
                                           GString           *string)
{
  sit_css_value_flags_print (font_variant_ligature_values,
                             G_N_ELEMENTS (font_variant_ligature_values),
                             value, string);
}

static const SitCssValueClass SIT_CSS_VALUE_FONT_VARIANT_LIGATURE = {
  "SitCssFontVariantLigatureValue",
  sit_css_value_enum_free,
  sit_css_value_enum_compute,
  NULL,
  sit_css_value_flags_equal,
  sit_css_value_enum_transition,
  NULL,
  NULL,
  sit_css_font_variant_ligature_value_print
};

static gboolean
ligature_value_is_valid (SitCssFontVariantLigature ligatures)
{
  if (((ligatures & SIT_CSS_FONT_VARIANT_LIGATURE_NORMAL) &&
       (ligatures != SIT_CSS_FONT_VARIANT_LIGATURE_NORMAL)) ||
      ((ligatures & SIT_CSS_FONT_VARIANT_LIGATURE_NONE) &&
       (ligatures != SIT_CSS_FONT_VARIANT_LIGATURE_NONE)) ||
      ((ligatures & SIT_CSS_FONT_VARIANT_LIGATURE_COMMON_LIGATURES) &&
       (ligatures & SIT_CSS_FONT_VARIANT_LIGATURE_NO_COMMON_LIGATURES)) ||
      ((ligatures & SIT_CSS_FONT_VARIANT_LIGATURE_DISCRETIONARY_LIGATURES) &&
       (ligatures & SIT_CSS_FONT_VARIANT_LIGATURE_NO_DISCRETIONARY_LIGATURES)) ||
      ((ligatures & SIT_CSS_FONT_VARIANT_LIGATURE_HISTORICAL_LIGATURES) &&
       (ligatures & SIT_CSS_FONT_VARIANT_LIGATURE_NO_HISTORICAL_LIGATURES)) ||
      ((ligatures & SIT_CSS_FONT_VARIANT_LIGATURE_CONTEXTUAL) &&
       (ligatures & SIT_CSS_FONT_VARIANT_LIGATURE_NO_CONTEXTUAL)))
    return FALSE;

  return TRUE;
}

SitCssValue *
_sit_css_font_variant_ligature_value_new (SitCssFontVariantLigature ligatures)
{
  SitCssValue *value;

  if (!ligature_value_is_valid (ligatures))
    return NULL;

  value = sit_css_value_new (SitCssValue, &SIT_CSS_VALUE_FONT_VARIANT_LIGATURE);
  value->value = ligatures;
  value->name = NULL;
  value->is_computed = TRUE;

  return value;
}

SitCssFontVariantLigature
_sit_css_font_variant_ligature_try_parse_one (SitCssParser              *parser,
                                              SitCssFontVariantLigature  base)
{
  guint i;
  SitCssFontVariantLigature value = 0;

  g_return_val_if_fail (parser != NULL, 0);

  for (i = 0; i < G_N_ELEMENTS (font_variant_ligature_values); i++)
    {
      if (sit_css_parser_try_ident (parser, font_variant_ligature_values[i].name))
        {
          value = font_variant_ligature_values[i].value;
          break;
        }
    }

  if (value == 0)
    return base; /* not parsing this value */

  if ((base | value) == base)
    return 0; /* repeated value */

  if (!ligature_value_is_valid (base | value))
    return 0; /* bad combination */

  return base | value;
}

SitCssFontVariantLigature
_sit_css_font_variant_ligature_value_get (const SitCssValue *value)
{
  g_return_val_if_fail (value->class == &SIT_CSS_VALUE_FONT_VARIANT_LIGATURE, SIT_CSS_FONT_VARIANT_LIGATURE_NORMAL);

  return value->value;
}

/* }}} */
/* {{{ SitCssFontVariantNumeric */

static FlagsValue font_variant_numeric_values[] = {
  { SIT_CSS_FONT_VARIANT_NUMERIC_NORMAL, "normal" },
  { SIT_CSS_FONT_VARIANT_NUMERIC_LINING_NUMS, "lining-nums" },
  { SIT_CSS_FONT_VARIANT_NUMERIC_OLDSTYLE_NUMS, "oldstyle-nums" },
  { SIT_CSS_FONT_VARIANT_NUMERIC_PROPORTIONAL_NUMS, "proportional-nums" },
  { SIT_CSS_FONT_VARIANT_NUMERIC_TABULAR_NUMS, "tabular-nums" },
  { SIT_CSS_FONT_VARIANT_NUMERIC_DIAGONAL_FRACTIONS, "diagonal-fractions" },
  { SIT_CSS_FONT_VARIANT_NUMERIC_STACKED_FRACTIONS, "stacked-fractions" },
  { SIT_CSS_FONT_VARIANT_NUMERIC_ORDINAL, "ordinal" },
  { SIT_CSS_FONT_VARIANT_NUMERIC_SLASHED_ZERO, "slashed-zero" }
};

static void
sit_css_font_variant_numeric_value_print (const SitCssValue *value,
                                          GString           *string)
{
  sit_css_value_flags_print (font_variant_numeric_values,
                             G_N_ELEMENTS (font_variant_numeric_values),
                             value, string);
}

static const SitCssValueClass SIT_CSS_VALUE_FONT_VARIANT_NUMERIC = {
  "SitCssFontVariantNumbericValue",
  sit_css_value_enum_free,
  sit_css_value_enum_compute,
  NULL,
  sit_css_value_flags_equal,
  sit_css_value_enum_transition,
  NULL,
  NULL,
  sit_css_font_variant_numeric_value_print
};

static gboolean
numeric_value_is_valid (SitCssFontVariantNumeric numeric)
{
  if (((numeric & SIT_CSS_FONT_VARIANT_NUMERIC_NORMAL) &&
       (numeric != SIT_CSS_FONT_VARIANT_NUMERIC_NORMAL)) ||
      ((numeric & SIT_CSS_FONT_VARIANT_NUMERIC_LINING_NUMS) &&
       (numeric & SIT_CSS_FONT_VARIANT_NUMERIC_OLDSTYLE_NUMS)) ||
      ((numeric & SIT_CSS_FONT_VARIANT_NUMERIC_PROPORTIONAL_NUMS) &&
       (numeric & SIT_CSS_FONT_VARIANT_NUMERIC_TABULAR_NUMS)) ||
      ((numeric & SIT_CSS_FONT_VARIANT_NUMERIC_DIAGONAL_FRACTIONS) &&
       (numeric & SIT_CSS_FONT_VARIANT_NUMERIC_STACKED_FRACTIONS)))
    return FALSE;

  return TRUE;
}

SitCssValue *
_sit_css_font_variant_numeric_value_new (SitCssFontVariantNumeric numeric)
{
  SitCssValue *value;

  if (!numeric_value_is_valid (numeric))
    return NULL;

  value = sit_css_value_new (SitCssValue, &SIT_CSS_VALUE_FONT_VARIANT_NUMERIC);
  value->value = numeric;
  value->name = NULL;
  value->is_computed = TRUE;

  return value;
}

SitCssFontVariantNumeric
_sit_css_font_variant_numeric_try_parse_one (SitCssParser             *parser,
                                             SitCssFontVariantNumeric  base)
{
  guint i;
  SitCssFontVariantNumeric value = 0;

  g_return_val_if_fail (parser != NULL, 0);

  for (i = 0; i < G_N_ELEMENTS (font_variant_numeric_values); i++)
    {
      if (sit_css_parser_try_ident (parser, font_variant_numeric_values[i].name))
        {
          value = font_variant_numeric_values[i].value;
          break;
        }
    }

  if (value == 0)
    return base; /* not parsing this value */

  if ((base | value) == base)
    return 0; /* repeated value */

  if (!numeric_value_is_valid (base | value))
    return 0; /* bad combination */

  return base | value;
}

SitCssFontVariantNumeric
_sit_css_font_variant_numeric_value_get (const SitCssValue *value)
{
  g_return_val_if_fail (value->class == &SIT_CSS_VALUE_FONT_VARIANT_NUMERIC, SIT_CSS_FONT_VARIANT_NUMERIC_NORMAL);

  return value->value;
}

/* }}} */
/* {{{ SitCssFontVariantEastAsian */

static FlagsValue font_variant_east_asian_values[] = {
  { SIT_CSS_FONT_VARIANT_EAST_ASIAN_NORMAL, "normal" },
  { SIT_CSS_FONT_VARIANT_EAST_ASIAN_JIS78, "jis78" },
  { SIT_CSS_FONT_VARIANT_EAST_ASIAN_JIS83, "jis83" },
  { SIT_CSS_FONT_VARIANT_EAST_ASIAN_JIS90, "jis90" },
  { SIT_CSS_FONT_VARIANT_EAST_ASIAN_JIS04, "jis04" },
  { SIT_CSS_FONT_VARIANT_EAST_ASIAN_SIMPLIFIED, "simplified" },
  { SIT_CSS_FONT_VARIANT_EAST_ASIAN_TRADITIONAL, "traditional" },
  { SIT_CSS_FONT_VARIANT_EAST_ASIAN_FULL_WIDTH, "full-width" },
  { SIT_CSS_FONT_VARIANT_EAST_ASIAN_PROPORTIONAL, "proportional-width" },
  { SIT_CSS_FONT_VARIANT_EAST_ASIAN_RUBY, "ruby" }
};

static void
sit_css_font_variant_east_asian_value_print (const SitCssValue *value,
                                             GString           *string)
{
  sit_css_value_flags_print (font_variant_east_asian_values,
                             G_N_ELEMENTS (font_variant_east_asian_values),
                             value, string);
}

static const SitCssValueClass SIT_CSS_VALUE_FONT_VARIANT_EAST_ASIAN = {
  "SitCssFontVariantEastAsianValue",
  sit_css_value_enum_free,
  sit_css_value_enum_compute,
  NULL,
  sit_css_value_flags_equal,
  sit_css_value_enum_transition,
  NULL,
  NULL,
  sit_css_font_variant_east_asian_value_print
};

static gboolean
east_asian_value_is_valid (SitCssFontVariantEastAsian east_asian)
{
  if ((east_asian & SIT_CSS_FONT_VARIANT_EAST_ASIAN_NORMAL) &&
      (east_asian != SIT_CSS_FONT_VARIANT_EAST_ASIAN_NORMAL))
    return FALSE;

  if (sit_popcount (east_asian & (SIT_CSS_FONT_VARIANT_EAST_ASIAN_JIS78 |
                                  SIT_CSS_FONT_VARIANT_EAST_ASIAN_JIS83 |
                                  SIT_CSS_FONT_VARIANT_EAST_ASIAN_JIS90 |
                                  SIT_CSS_FONT_VARIANT_EAST_ASIAN_JIS04 |
                                  SIT_CSS_FONT_VARIANT_EAST_ASIAN_SIMPLIFIED |
                                  SIT_CSS_FONT_VARIANT_EAST_ASIAN_TRADITIONAL)) > 1)
    return FALSE;

  if (sit_popcount (east_asian & (SIT_CSS_FONT_VARIANT_EAST_ASIAN_FULL_WIDTH |
                                  SIT_CSS_FONT_VARIANT_EAST_ASIAN_PROPORTIONAL)) > 1)
    return FALSE;

  return TRUE;
}

SitCssValue *
_sit_css_font_variant_east_asian_value_new (SitCssFontVariantEastAsian east_asian)
{
  SitCssValue *value;

  if (!east_asian_value_is_valid (east_asian))
    return NULL;

  value = sit_css_value_new (SitCssValue, &SIT_CSS_VALUE_FONT_VARIANT_EAST_ASIAN);
  value->value = east_asian;
  value->name = NULL;
  value->is_computed = TRUE;

  return value;
}

SitCssFontVariantEastAsian
_sit_css_font_variant_east_asian_try_parse_one (SitCssParser               *parser,
                                                SitCssFontVariantEastAsian  base)
{
  guint i;
  SitCssFontVariantEastAsian value = 0;

  g_return_val_if_fail (parser != NULL, 0);

  for (i = 0; i < G_N_ELEMENTS (font_variant_east_asian_values); i++)
    {
      if (sit_css_parser_try_ident (parser, font_variant_east_asian_values[i].name))
        {
          value = font_variant_east_asian_values[i].value;
          break;
        }
    }

  if (value == 0)
    return base; /* not parsing this value */

  if ((base | value) == base)
    return 0; /* repeated value */

  if (!east_asian_value_is_valid (base | value))
    return 0; /* bad combination */

  return base | value;
}

SitCssFontVariantEastAsian
_sit_css_font_variant_east_asian_value_get (const SitCssValue *value)
{
  g_return_val_if_fail (value->class == &SIT_CSS_VALUE_FONT_VARIANT_EAST_ASIAN, SIT_CSS_FONT_VARIANT_EAST_ASIAN_NORMAL);

  return value->value;
}

/* }}} */
/* {{{ SitTextTransform */

static const SitCssValueClass SIT_CSS_VALUE_TEXT_TRANSFORM = {
  "SitCssTextTransformValue",
  sit_css_value_enum_free,
  sit_css_value_enum_compute,
  NULL,
  sit_css_value_enum_equal,
  sit_css_value_enum_transition,
  NULL,
  NULL,
  sit_css_value_enum_print
};

static SitCssValue text_transform_values[] = {
  { &SIT_CSS_VALUE_TEXT_TRANSFORM, 1, 1, 0, 0, SIT_CSS_TEXT_TRANSFORM_NONE, "none" },
  { &SIT_CSS_VALUE_TEXT_TRANSFORM, 1, 1, 0, 0, SIT_CSS_TEXT_TRANSFORM_LOWERCASE, "lowercase" },
  { &SIT_CSS_VALUE_TEXT_TRANSFORM, 1, 1, 0, 0, SIT_CSS_TEXT_TRANSFORM_UPPERCASE, "uppercase" },
  { &SIT_CSS_VALUE_TEXT_TRANSFORM, 1, 1, 0, 0, SIT_CSS_TEXT_TRANSFORM_CAPITALIZE, "capitalize" },
};

SitCssValue *
_sit_css_text_transform_value_new (SitTextTransform transform)
{
  g_return_val_if_fail (transform < G_N_ELEMENTS (text_transform_values), NULL);

  return sit_css_value_ref (&text_transform_values[transform]);
}

SitCssValue *
_sit_css_text_transform_value_try_parse (SitCssParser *parser)
{
  guint i;

  g_return_val_if_fail (parser != NULL, NULL);

  for (i = 0; i < G_N_ELEMENTS (text_transform_values); i++)
    {
      if (sit_css_parser_try_ident (parser, text_transform_values[i].name))
        return sit_css_value_ref (&text_transform_values[i]);
    }

  return NULL;
}

SitTextTransform
_sit_css_text_transform_value_get (const SitCssValue *value)
{
  g_return_val_if_fail (value->class == &SIT_CSS_VALUE_TEXT_TRANSFORM, SIT_CSS_TEXT_TRANSFORM_NONE);

  return value->value;
}

/* }}} */
/* vim:set foldmethod=marker: */
