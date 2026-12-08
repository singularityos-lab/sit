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
 * Authors: Benjamin Otte <otte@gnome.org>
 */

#include "config.h"

#include "sitprivate.h"
#include "sitcssstyleprivate.h"

#include "sitcssanimationprivate.h"
#include "sit/render/sitsymbolicpaintable.h"
#include "sitcssarrayvalueprivate.h"
#include "sitcsscustompropertypoolprivate.h"
#include "sitcssenumvalueprivate.h"
#include "sitcssimagevalueprivate.h"
#include "sitcssinheritvalueprivate.h"
#include "sitcssinitialvalueprivate.h"
#include "sitcssnumbervalueprivate.h"
#include "sitcsscolorvalueprivate.h"
#include "sitcsspalettevalueprivate.h"
#include "sitcssshadowvalueprivate.h"
#include "sitcssshorthandpropertyprivate.h"
#include "sitcssstringvalueprivate.h"
#include "sitcssfontvariationsvalueprivate.h"
#include "sitcssfontfeaturesvalueprivate.h"
#include "sitcsslineheightvalueprivate.h"
#include "sitcssstylepropertyprivate.h"
#include "sitcsstransitionprivate.h"
#include "sitstyleanimationprivate.h"
#include "sitstylepropertyprivate.h"
#include "sitstyleproviderprivate.h"
#include "sitcssvaluesprivate.h"

G_DEFINE_ABSTRACT_TYPE (SitCssStyle, sit_css_style, G_TYPE_OBJECT)

static SitCssSection *
sit_css_style_real_get_section (SitCssStyle *style,
                                guint        id)
{
  return NULL;
}

static gboolean
sit_css_style_real_is_static (SitCssStyle *style)
{
  return TRUE;
}


static void
sit_css_style_finalize (GObject *object)
{
  SitCssStyle *style = SIT_CSS_STYLE (object);

  sit_css_values_unref ((SitCssValues *)style->core);
  sit_css_values_unref ((SitCssValues *)style->background);
  sit_css_values_unref ((SitCssValues *)style->border);
  sit_css_values_unref ((SitCssValues *)style->icon);
  sit_css_values_unref ((SitCssValues *)style->outline);
  sit_css_values_unref ((SitCssValues *)style->font);
  sit_css_values_unref ((SitCssValues *)style->text_decoration);
  sit_css_values_unref ((SitCssValues *)style->font_variant);
  sit_css_values_unref ((SitCssValues *)style->animation);
  sit_css_values_unref ((SitCssValues *)style->transition);
  sit_css_values_unref ((SitCssValues *)style->size);
  sit_css_values_unref ((SitCssValues *)style->other);
  sit_css_values_unref ((SitCssValues *)style->used);

  if (style->variables)
    sit_css_variable_set_unref (style->variables);

  G_OBJECT_CLASS (sit_css_style_parent_class)->finalize (object);
}

static void
sit_css_style_class_init (SitCssStyleClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->finalize = sit_css_style_finalize;

  klass->get_section = sit_css_style_real_get_section;
  klass->is_static = sit_css_style_real_is_static;
}

static void
sit_css_style_init (SitCssStyle *style)
{
}

SitCssValue *
sit_css_style_get_value (SitCssStyle *style,
                         guint        id)
{
  return sit_css_style_get_used_value (style, id);
}

SitCssValue *
sit_css_style_get_used_value (SitCssStyle *style,
                              guint        id)
{
  switch (id)
    {
    case SIT_CSS_PROPERTY_COLOR:
      return style->used->color;
    case SIT_CSS_PROPERTY_ICON_PALETTE:
      return style->used->icon_palette;
    case SIT_CSS_PROPERTY_BACKGROUND_COLOR:
      return style->used->background_color;
    case SIT_CSS_PROPERTY_BOX_SHADOW:
      return style->used->box_shadow;
    case SIT_CSS_PROPERTY_BACKGROUND_IMAGE:
      return style->used->background_image;
    case SIT_CSS_PROPERTY_BORDER_TOP_COLOR:
      return style->used->border_top_color;
    case SIT_CSS_PROPERTY_BORDER_RIGHT_COLOR:
      return style->used->border_right_color;
    case SIT_CSS_PROPERTY_BORDER_BOTTOM_COLOR:
      return style->used->border_bottom_color;
    case SIT_CSS_PROPERTY_BORDER_LEFT_COLOR:
      return style->used->border_left_color;
    case SIT_CSS_PROPERTY_BORDER_IMAGE_SOURCE:
      return style->used->border_image_source;
    case SIT_CSS_PROPERTY_ICON_SHADOW:
      return style->used->icon_shadow;
    case SIT_CSS_PROPERTY_OUTLINE_COLOR:
      return style->used->outline_color;
    case SIT_CSS_PROPERTY_CARET_COLOR:
      return style->used->caret_color;
    case SIT_CSS_PROPERTY_SECONDARY_CARET_COLOR:
      return style->used->secondary_caret_color;
    case SIT_CSS_PROPERTY_TEXT_SHADOW:
      return style->used->text_shadow;
    case SIT_CSS_PROPERTY_TEXT_DECORATION_COLOR:
      return style->used->text_decoration_color;
    case SIT_CSS_PROPERTY_ICON_SOURCE:
      return style->used->icon_source;

    default:
      return sit_css_style_get_computed_value (style, id);
    }
}

SitCssValue *
sit_css_style_get_computed_value (SitCssStyle *style,
                                  guint        id)
{
  switch (id)
    {
    case SIT_CSS_PROPERTY_COLOR:
      return style->core->color;
    case SIT_CSS_PROPERTY_DPI:
      return style->core->dpi;
    case SIT_CSS_PROPERTY_FONT_SIZE:
      return style->core->font_size;
    case SIT_CSS_PROPERTY_ICON_PALETTE:
      return style->core->icon_palette;
    case SIT_CSS_PROPERTY_BACKGROUND_COLOR:
      return style->background->background_color;
    case SIT_CSS_PROPERTY_FONT_FAMILY:
      return style->font->font_family;
    case SIT_CSS_PROPERTY_FONT_STYLE:
      return style->font->font_style;
    case SIT_CSS_PROPERTY_FONT_WEIGHT:
      return style->font->font_weight;
    case SIT_CSS_PROPERTY_FONT_STRETCH:
      return style->font->font_stretch;
    case SIT_CSS_PROPERTY_LETTER_SPACING:
      return style->font->letter_spacing;
    case SIT_CSS_PROPERTY_LINE_HEIGHT:
      return style->font->line_height;
    case SIT_CSS_PROPERTY_TEXT_DECORATION_LINE:
      return style->text_decoration->text_decoration_line;
    case SIT_CSS_PROPERTY_TEXT_DECORATION_COLOR:
      return style->text_decoration->text_decoration_color;
    case SIT_CSS_PROPERTY_TEXT_DECORATION_STYLE:
      return style->text_decoration->text_decoration_style;
    case SIT_CSS_PROPERTY_TEXT_TRANSFORM:
      return style->font_variant->text_transform;
    case SIT_CSS_PROPERTY_FONT_KERNING:
      return style->font_variant->font_kerning;
    case SIT_CSS_PROPERTY_FONT_VARIANT_LIGATURES:
      return style->font_variant->font_variant_ligatures;
    case SIT_CSS_PROPERTY_FONT_VARIANT_POSITION:
      return style->font_variant->font_variant_position;
    case SIT_CSS_PROPERTY_FONT_VARIANT_CAPS:
      return style->font_variant->font_variant_caps;
    case SIT_CSS_PROPERTY_FONT_VARIANT_NUMERIC:
      return style->font_variant->font_variant_numeric;
    case SIT_CSS_PROPERTY_FONT_VARIANT_ALTERNATES:
      return style->font_variant->font_variant_alternates;
    case SIT_CSS_PROPERTY_FONT_VARIANT_EAST_ASIAN:
      return style->font_variant->font_variant_east_asian;
    case SIT_CSS_PROPERTY_TEXT_SHADOW:
      return style->font->text_shadow;
    case SIT_CSS_PROPERTY_BOX_SHADOW:
      return style->background->box_shadow;
    case SIT_CSS_PROPERTY_MARGIN_TOP:
      return style->size->margin_top;
    case SIT_CSS_PROPERTY_MARGIN_LEFT:
      return style->size->margin_left;
    case SIT_CSS_PROPERTY_MARGIN_BOTTOM:
      return style->size->margin_bottom;
    case SIT_CSS_PROPERTY_MARGIN_RIGHT:
      return style->size->margin_right;
    case SIT_CSS_PROPERTY_PADDING_TOP:
      return style->size->padding_top;
    case SIT_CSS_PROPERTY_PADDING_LEFT:
      return style->size->padding_left;
    case SIT_CSS_PROPERTY_PADDING_BOTTOM:
      return style->size->padding_bottom;
    case SIT_CSS_PROPERTY_PADDING_RIGHT:
      return style->size->padding_right;
    case SIT_CSS_PROPERTY_BORDER_TOP_STYLE:
      return style->border->border_top_style;
    case SIT_CSS_PROPERTY_BORDER_TOP_WIDTH:
      return style->border->border_top_width;
    case SIT_CSS_PROPERTY_BORDER_LEFT_STYLE:
      return style->border->border_left_style;
    case SIT_CSS_PROPERTY_BORDER_LEFT_WIDTH:
      return style->border->border_left_width;
    case SIT_CSS_PROPERTY_BORDER_BOTTOM_STYLE:
      return style->border->border_bottom_style;
    case SIT_CSS_PROPERTY_BORDER_BOTTOM_WIDTH:
      return style->border->border_bottom_width;
    case SIT_CSS_PROPERTY_BORDER_RIGHT_STYLE:
      return style->border->border_right_style;
    case SIT_CSS_PROPERTY_BORDER_RIGHT_WIDTH:
      return style->border->border_right_width;
    case SIT_CSS_PROPERTY_BORDER_TOP_LEFT_RADIUS:
      return style->border->border_top_left_radius;
    case SIT_CSS_PROPERTY_BORDER_TOP_RIGHT_RADIUS:
      return style->border->border_top_right_radius;
    case SIT_CSS_PROPERTY_BORDER_BOTTOM_RIGHT_RADIUS:
      return style->border->border_bottom_right_radius;
    case SIT_CSS_PROPERTY_BORDER_BOTTOM_LEFT_RADIUS:
      return style->border->border_bottom_left_radius;
    case SIT_CSS_PROPERTY_OUTLINE_STYLE:
      return style->outline->outline_style;
    case SIT_CSS_PROPERTY_OUTLINE_WIDTH:
      return style->outline->outline_width;
    case SIT_CSS_PROPERTY_OUTLINE_OFFSET:
      return style->outline->outline_offset;
    case SIT_CSS_PROPERTY_BACKGROUND_CLIP:
      return style->background->background_clip;
    case SIT_CSS_PROPERTY_BACKGROUND_ORIGIN:
      return style->background->background_origin;
    case SIT_CSS_PROPERTY_BACKGROUND_SIZE:
      return style->background->background_size;
    case SIT_CSS_PROPERTY_BACKGROUND_POSITION:
      return style->background->background_position;
    case SIT_CSS_PROPERTY_BORDER_TOP_COLOR:
      return style->border->border_top_color;
    case SIT_CSS_PROPERTY_BORDER_RIGHT_COLOR:
      return style->border->border_right_color;
    case SIT_CSS_PROPERTY_BORDER_BOTTOM_COLOR:
      return style->border->border_bottom_color;
    case SIT_CSS_PROPERTY_BORDER_LEFT_COLOR:
      return style->border->border_left_color;
    case SIT_CSS_PROPERTY_OUTLINE_COLOR:
      return style->outline->outline_color;
    case SIT_CSS_PROPERTY_BACKGROUND_REPEAT:
      return style->background->background_repeat;
    case SIT_CSS_PROPERTY_BACKGROUND_IMAGE:
      return style->background->background_image;
    case SIT_CSS_PROPERTY_BACKGROUND_BLEND_MODE:
      return style->background->background_blend_mode;
    case SIT_CSS_PROPERTY_BORDER_IMAGE_SOURCE:
      return style->border->border_image_source;
    case SIT_CSS_PROPERTY_BORDER_IMAGE_REPEAT:
      return style->border->border_image_repeat;
    case SIT_CSS_PROPERTY_BORDER_IMAGE_SLICE:
      return style->border->border_image_slice;
    case SIT_CSS_PROPERTY_BORDER_IMAGE_WIDTH:
      return style->border->border_image_width;
    case SIT_CSS_PROPERTY_ICON_SOURCE:
      return style->other->icon_source;
    case SIT_CSS_PROPERTY_ICON_SIZE:
      return style->icon->icon_size;
    case SIT_CSS_PROPERTY_ICON_SHADOW:
      return style->icon->icon_shadow;
    case SIT_CSS_PROPERTY_ICON_STYLE:
      return style->icon->icon_style;
    case SIT_CSS_PROPERTY_ICON_TRANSFORM:
      return style->other->icon_transform;
    case SIT_CSS_PROPERTY_ICON_FILTER:
      return style->other->icon_filter;
    case SIT_CSS_PROPERTY_ICON_WEIGHT:
      return style->icon->icon_weight;
    case SIT_CSS_PROPERTY_BORDER_SPACING:
      return style->size->border_spacing;
    case SIT_CSS_PROPERTY_TRANSFORM:
      return style->other->transform;
    case SIT_CSS_PROPERTY_TRANSFORM_ORIGIN:
      return style->other->transform_origin;
    case SIT_CSS_PROPERTY_MIN_WIDTH:
      return style->size->min_width;
    case SIT_CSS_PROPERTY_MIN_HEIGHT:
      return style->size->min_height;
    case SIT_CSS_PROPERTY_TRANSITION_PROPERTY:
      return style->transition->transition_property;
    case SIT_CSS_PROPERTY_TRANSITION_DURATION:
      return style->transition->transition_duration;
    case SIT_CSS_PROPERTY_TRANSITION_TIMING_FUNCTION:
      return style->transition->transition_timing_function;
    case SIT_CSS_PROPERTY_TRANSITION_DELAY:
      return style->transition->transition_delay;
    case SIT_CSS_PROPERTY_ANIMATION_NAME:
      return style->animation->animation_name;
    case SIT_CSS_PROPERTY_ANIMATION_DURATION:
      return style->animation->animation_duration;
    case SIT_CSS_PROPERTY_ANIMATION_TIMING_FUNCTION:
      return style->animation->animation_timing_function;
    case SIT_CSS_PROPERTY_ANIMATION_ITERATION_COUNT:
      return style->animation->animation_iteration_count;
    case SIT_CSS_PROPERTY_ANIMATION_DIRECTION:
      return style->animation->animation_direction;
    case SIT_CSS_PROPERTY_ANIMATION_PLAY_STATE:
      return style->animation->animation_play_state;
    case SIT_CSS_PROPERTY_ANIMATION_DELAY:
      return style->animation->animation_delay;
    case SIT_CSS_PROPERTY_ANIMATION_FILL_MODE:
      return style->animation->animation_fill_mode;
    case SIT_CSS_PROPERTY_OPACITY:
      return style->other->opacity;
    case SIT_CSS_PROPERTY_BACKDROP_FILTER:
      return style->other->backdrop_filter;
    case SIT_CSS_PROPERTY_FILTER:
      return style->other->filter;
    case SIT_CSS_PROPERTY_CARET_COLOR:
      return style->font->caret_color;
    case SIT_CSS_PROPERTY_SECONDARY_CARET_COLOR:
      return style->font->secondary_caret_color;
    case SIT_CSS_PROPERTY_FONT_FEATURE_SETTINGS:
      return style->font->font_feature_settings;
    case SIT_CSS_PROPERTY_FONT_VARIATION_SETTINGS:
      return style->font->font_variation_settings;

    default:
      g_assert_not_reached ();
    }
}

SitCssSection *
sit_css_style_get_section (SitCssStyle *style,
                           guint        id)
{
  sit_internal_return_val_if_fail (SIT_IS_CSS_STYLE (style), NULL);

  return SIT_CSS_STYLE_GET_CLASS (style)->get_section (style, id);
}

gboolean
sit_css_style_is_static (SitCssStyle *style)
{
  return SIT_CSS_STYLE_GET_CLASS (style)->is_static (style);
}

SitCssStaticStyle *
sit_css_style_get_static_style (SitCssStyle *style)
{
  sit_internal_return_val_if_fail (SIT_IS_CSS_STYLE (style), NULL);

  return SIT_CSS_STYLE_GET_CLASS (style)->get_static_style (style);
}

SitCssValue *
sit_css_style_get_original_value (SitCssStyle *style,
                                  guint        id)
{
  sit_internal_return_val_if_fail (SIT_IS_CSS_STYLE (style), NULL);

  return SIT_CSS_STYLE_GET_CLASS (style)->get_original_value (style, id);
}

/*
 * sit_css_style_print:
 * @style: a `SitCssStyle`
 * @string: the `GString` to print to
 * @indent: level of indentation to use
 * @skip_initial: %TRUE to skip properties that have their initial value
 *
 * Print the @style to @string, in CSS format. Every property is printed
 * on a line by itself, indented by @indent spaces. If @skip_initial is
 * %TRUE, properties are only printed if their value in @style is different
 * from the initial value of the property.
 *
 * Returns: %TRUE is any properties have been printed
 */
gboolean
sit_css_style_print (SitCssStyle *style,
                     GString     *string,
                     guint        indent,
                     gboolean     skip_initial)
{
  guint i;
  gboolean retval = FALSE;

  g_return_val_if_fail (SIT_IS_CSS_STYLE (style), FALSE);
  g_return_val_if_fail (string != NULL, FALSE);

  for (i = 0; i < _sit_css_style_property_get_n_properties (); i++)
    {
      SitCssSection *section;
      SitCssStyleProperty *prop;
      SitCssValue *value, *computed, *initial;
      const char *name;

      prop = _sit_css_style_property_lookup_by_id (i);
      name = _sit_style_property_get_name (SIT_STYLE_PROPERTY (prop));
      computed = sit_css_style_get_computed_value (style, i);
      value = sit_css_style_get_used_value (style, i);
      initial = _sit_css_style_property_get_initial_value (prop);

      section = sit_css_style_get_section (style, i);
      if (skip_initial)
        {
          if (!section &&
              (computed == initial ||
               !sit_css_value_contains_current_color (computed)))
            continue;
        }

      g_string_append_printf (string, "%*s%s: ", indent, "", name);
      sit_css_value_print (value, string);
      g_string_append_c (string, ';');

      if (section)
        {
          g_string_append (string, " /* ");
          sit_css_section_print (section, string);
          g_string_append (string, " */");
        }

      g_string_append_c (string, '\n');

      retval = TRUE;
    }

    if (style->variables)
      {
        SitCssCustomPropertyPool *pool = sit_css_custom_property_pool_get ();
        GArray *ids = sit_css_variable_set_list_ids (style->variables);

        for (i = 0; i < ids->len; i++)
          {
            int id = g_array_index (ids, int, i);
            const char *name = sit_css_custom_property_pool_get_name (pool, id);
            SitCssVariableSet *source;
            SitCssVariableValue *value = sit_css_variable_set_lookup (style->variables, id, &source);

            if (!value)
              continue;

            if (source != style->variables && skip_initial)
              continue;

            g_string_append_printf (string, "%*s%s: ", indent, "", name);
            sit_css_variable_value_print (value, string);
            g_string_append_c (string, ';');

            if (value->section)
              {
                g_string_append (string, " /* ");
                sit_css_section_print (value->section, string);
                g_string_append (string, " */");
              }

            g_string_append_c (string, '\n');
          }

        retval = TRUE;

        g_array_unref (ids);
      }

  return retval;
}

char *
sit_css_style_to_string (SitCssStyle *style)
{
  GString *string;

  g_return_val_if_fail (SIT_IS_CSS_STYLE (style), NULL);

  string = g_string_new ("");

  sit_css_style_print (style, string, 0, FALSE);

  return g_string_free (string, FALSE);
}

static PangoUnderline
get_pango_underline_from_style (SitTextDecorationStyle style)
{
  switch (style)
    {
    case SIT_CSS_TEXT_DECORATION_STYLE_DOUBLE:
      return PANGO_UNDERLINE_DOUBLE_LINE;
    case SIT_CSS_TEXT_DECORATION_STYLE_WAVY:
      return PANGO_UNDERLINE_ERROR_LINE;
    case SIT_CSS_TEXT_DECORATION_STYLE_SOLID:
    default:
      return PANGO_UNDERLINE_SINGLE_LINE;
    }

  g_return_val_if_reached (PANGO_UNDERLINE_SINGLE);
}

PangoTextTransform
sit_css_style_get_pango_text_transform (SitCssStyle *style)
{
  switch (_sit_css_text_transform_value_get (style->font_variant->text_transform))
    {
    case SIT_CSS_TEXT_TRANSFORM_NONE:
      return PANGO_TEXT_TRANSFORM_NONE;
    case SIT_CSS_TEXT_TRANSFORM_LOWERCASE:
      return PANGO_TEXT_TRANSFORM_LOWERCASE;
    case SIT_CSS_TEXT_TRANSFORM_UPPERCASE:
      return PANGO_TEXT_TRANSFORM_UPPERCASE;
    case SIT_CSS_TEXT_TRANSFORM_CAPITALIZE:
      return PANGO_TEXT_TRANSFORM_CAPITALIZE;
    default:
      return PANGO_TEXT_TRANSFORM_NONE;
    }
}

static PangoOverline
get_pango_overline_from_style (SitTextDecorationStyle style)
{
  return PANGO_OVERLINE_SINGLE;
}

static PangoAttrList *
add_pango_attr (PangoAttrList  *attrs,
                PangoAttribute *attr)
{
  if (attrs == NULL)
    attrs = pango_attr_list_new ();

  pango_attr_list_insert (attrs, attr);

  return attrs;
}

static void
append_separated (GString    **s,
                  const char  *text)
{
  if (G_UNLIKELY (!*s))
    *s = g_string_new (NULL);

  if ((*s)->len > 0)
    g_string_append (*s, ", ");

  g_string_append (*s, text);
}

char *
sit_css_style_compute_font_features (SitCssStyle *style)
{
  SitCssFontVariantLigature ligatures;
  SitCssFontVariantNumeric numeric;
  SitCssFontVariantEastAsian east_asian;
  char *settings;
  GString *s = NULL;

  switch (_sit_css_font_kerning_value_get (style->font_variant->font_kerning))
    {
    case SIT_CSS_FONT_KERNING_NORMAL:
      append_separated (&s, "kern 1");
      break;
    case SIT_CSS_FONT_KERNING_NONE:
      append_separated (&s, "kern 0");
      break;
    case SIT_CSS_FONT_KERNING_AUTO:
    default:
      break;
    }

  ligatures = _sit_css_font_variant_ligature_value_get (style->font_variant->font_variant_ligatures);
  if (ligatures == SIT_CSS_FONT_VARIANT_LIGATURE_NORMAL)
    {
      /* all defaults */
    }
  else if (ligatures == SIT_CSS_FONT_VARIANT_LIGATURE_NONE)
    append_separated (&s, "liga 0, clig 0, dlig 0, hlig 0, calt 0");
  else
    {
      if (ligatures & SIT_CSS_FONT_VARIANT_LIGATURE_COMMON_LIGATURES)
        append_separated (&s, "liga 1, clig 1");
      if (ligatures & SIT_CSS_FONT_VARIANT_LIGATURE_NO_COMMON_LIGATURES)
        append_separated (&s, "liga 0, clig 0");
      if (ligatures & SIT_CSS_FONT_VARIANT_LIGATURE_DISCRETIONARY_LIGATURES)
        append_separated (&s, "dlig 1");
      if (ligatures & SIT_CSS_FONT_VARIANT_LIGATURE_NO_DISCRETIONARY_LIGATURES)
        append_separated (&s, "dlig 0");
      if (ligatures & SIT_CSS_FONT_VARIANT_LIGATURE_HISTORICAL_LIGATURES)
        append_separated (&s, "hlig 1");
      if (ligatures & SIT_CSS_FONT_VARIANT_LIGATURE_NO_HISTORICAL_LIGATURES)
        append_separated (&s, "hlig 0");
      if (ligatures & SIT_CSS_FONT_VARIANT_LIGATURE_CONTEXTUAL)
        append_separated (&s, "calt 1");
      if (ligatures & SIT_CSS_FONT_VARIANT_LIGATURE_NO_CONTEXTUAL)
        append_separated (&s, "calt 0");
    }

  switch (_sit_css_font_variant_position_value_get (style->font_variant->font_variant_position))
    {
    case SIT_CSS_FONT_VARIANT_POSITION_SUB:
      append_separated (&s, "subs 1");
      break;
    case SIT_CSS_FONT_VARIANT_POSITION_SUPER:
      append_separated (&s, "sups 1");
      break;
    case SIT_CSS_FONT_VARIANT_POSITION_NORMAL:
    default:
      break;
    }

  numeric = _sit_css_font_variant_numeric_value_get (style->font_variant->font_variant_numeric);
  if (numeric == SIT_CSS_FONT_VARIANT_NUMERIC_NORMAL)
    {
      /* all defaults */
    }
  else
    {
      if (numeric & SIT_CSS_FONT_VARIANT_NUMERIC_LINING_NUMS)
        append_separated (&s, "lnum 1");
      if (numeric & SIT_CSS_FONT_VARIANT_NUMERIC_OLDSTYLE_NUMS)
        append_separated (&s, "onum 1");
      if (numeric & SIT_CSS_FONT_VARIANT_NUMERIC_PROPORTIONAL_NUMS)
        append_separated (&s, "pnum 1");
      if (numeric & SIT_CSS_FONT_VARIANT_NUMERIC_TABULAR_NUMS)
        append_separated (&s, "tnum 1");
      if (numeric & SIT_CSS_FONT_VARIANT_NUMERIC_DIAGONAL_FRACTIONS)
        append_separated (&s, "frac 1");
      if (numeric & SIT_CSS_FONT_VARIANT_NUMERIC_STACKED_FRACTIONS)
        append_separated (&s, "afrc 1");
      if (numeric & SIT_CSS_FONT_VARIANT_NUMERIC_ORDINAL)
        append_separated (&s, "ordn 1");
      if (numeric & SIT_CSS_FONT_VARIANT_NUMERIC_SLASHED_ZERO)
        append_separated (&s, "zero 1");
    }

  switch (_sit_css_font_variant_alternate_value_get (style->font_variant->font_variant_alternates))
    {
    case SIT_CSS_FONT_VARIANT_ALTERNATE_HISTORICAL_FORMS:
      append_separated (&s, "hist 1");
      break;
    case SIT_CSS_FONT_VARIANT_ALTERNATE_NORMAL:
    default:
      break;
    }

  east_asian = _sit_css_font_variant_east_asian_value_get (style->font_variant->font_variant_east_asian);
  if (east_asian == SIT_CSS_FONT_VARIANT_EAST_ASIAN_NORMAL)
    {
      /* all defaults */
    }
  else
    {
      if (east_asian & SIT_CSS_FONT_VARIANT_EAST_ASIAN_JIS78)
        append_separated (&s, "jp78 1");
      if (east_asian & SIT_CSS_FONT_VARIANT_EAST_ASIAN_JIS83)
        append_separated (&s, "jp83 1");
      if (east_asian & SIT_CSS_FONT_VARIANT_EAST_ASIAN_JIS90)
        append_separated (&s, "jp90 1");
      if (east_asian & SIT_CSS_FONT_VARIANT_EAST_ASIAN_JIS04)
        append_separated (&s, "jp04 1");
      if (east_asian & SIT_CSS_FONT_VARIANT_EAST_ASIAN_SIMPLIFIED)
        append_separated (&s, "smpl 1");
      if (east_asian & SIT_CSS_FONT_VARIANT_EAST_ASIAN_TRADITIONAL)
        append_separated (&s, "trad 1");
      if (east_asian & SIT_CSS_FONT_VARIANT_EAST_ASIAN_FULL_WIDTH)
        append_separated (&s, "fwid 1");
      if (east_asian & SIT_CSS_FONT_VARIANT_EAST_ASIAN_PROPORTIONAL)
        append_separated (&s, "pwid 1");
      if (east_asian & SIT_CSS_FONT_VARIANT_EAST_ASIAN_RUBY)
        append_separated (&s, "ruby 1");
    }

  settings = sit_css_font_features_value_get_features (style->font->font_feature_settings);
  if (settings)
    {
      append_separated (&s, settings);
      g_free (settings);
    }

  if (s)
    return g_string_free (s, FALSE);
  else
    return NULL;
}

PangoAttrList *
sit_css_style_get_pango_attributes (SitCssStyle *style)
{
  PangoAttrList *attrs = NULL;
  SitTextDecorationLine decoration_line;
  SitTextDecorationStyle decoration_style;
  const SitRGBA *color;
  const SitRGBA *decoration_color;
  gboolean has_decoration_color;
  double letter_spacing;

  /* text-decoration */
  decoration_line = _sit_css_text_decoration_line_value_get (style->text_decoration->text_decoration_line);
  decoration_style = _sit_css_text_decoration_style_value_get (style->text_decoration->text_decoration_style);

  color = sit_css_color_value_get_rgba (style->used->color);
  decoration_color = sit_css_color_value_get_rgba (style->used->text_decoration_color);

  has_decoration_color = !sit_rgba_equal (color, decoration_color);

  if (decoration_line & SIT_CSS_TEXT_DECORATION_LINE_UNDERLINE)
    {
      attrs = add_pango_attr (attrs, pango_attr_underline_new (get_pango_underline_from_style (decoration_style)));
      if (has_decoration_color)
        attrs = add_pango_attr (attrs, pango_attr_underline_color_new (decoration_color->red * 65535. + 0.5,
                                                                       decoration_color->green * 65535. + 0.5,
                                                                       decoration_color->blue * 65535. + 0.5));
    }
  if (decoration_line & SIT_CSS_TEXT_DECORATION_LINE_OVERLINE)
    {
      attrs = add_pango_attr (attrs, pango_attr_overline_new (get_pango_overline_from_style (decoration_style)));
      if (has_decoration_color)
        attrs = add_pango_attr (attrs, pango_attr_overline_color_new (decoration_color->red * 65535. + 0.5,
                                                                      decoration_color->green * 65535. + 0.5,
                                                                      decoration_color->blue * 65535. + 0.5));
    }
  if (decoration_line & SIT_CSS_TEXT_DECORATION_LINE_LINE_THROUGH)
    {
      attrs = add_pango_attr (attrs, pango_attr_strikethrough_new (TRUE));
      if (has_decoration_color)
        attrs = add_pango_attr (attrs, pango_attr_strikethrough_color_new (decoration_color->red * 65535. + 0.5,
                                                                           decoration_color->green * 65535. + 0.5,
                                                                           decoration_color->blue * 65535. + 0.5));
    }

  /* letter-spacing */
  letter_spacing = sit_css_number_value_get (style->font->letter_spacing, 100);
  if (letter_spacing != 0)
    {
      attrs = add_pango_attr (attrs, pango_attr_letter_spacing_new (letter_spacing * PANGO_SCALE));
    }

  /* line-height */
  {
    double height = sit_css_line_height_value_get (style->font->line_height);
    if (height != 0.0)
      {
        if (sit_css_number_value_get_dimension (style->font->line_height) == SIT_CSS_DIMENSION_LENGTH)
          attrs = add_pango_attr (attrs, pango_attr_line_height_new_absolute (height * PANGO_SCALE));
        else
          attrs = add_pango_attr (attrs, pango_attr_line_height_new (height));
      }
   }

  /* casing variants */
  switch (_sit_css_font_variant_caps_value_get (style->font_variant->font_variant_caps))
    {
    case SIT_CSS_FONT_VARIANT_CAPS_SMALL_CAPS:
      attrs = add_pango_attr (attrs, pango_attr_variant_new (PANGO_VARIANT_SMALL_CAPS));
      break;
    case SIT_CSS_FONT_VARIANT_CAPS_ALL_SMALL_CAPS:
      attrs = add_pango_attr (attrs, pango_attr_variant_new (PANGO_VARIANT_ALL_SMALL_CAPS));
      break;
    case SIT_CSS_FONT_VARIANT_CAPS_PETITE_CAPS:
      attrs = add_pango_attr (attrs, pango_attr_variant_new (PANGO_VARIANT_PETITE_CAPS));
      break;
    case SIT_CSS_FONT_VARIANT_CAPS_ALL_PETITE_CAPS:
      attrs = add_pango_attr (attrs, pango_attr_variant_new (PANGO_VARIANT_ALL_PETITE_CAPS));
      break;
    case SIT_CSS_FONT_VARIANT_CAPS_UNICASE:
      attrs = add_pango_attr (attrs, pango_attr_variant_new (PANGO_VARIANT_UNICASE));
      break;
    case SIT_CSS_FONT_VARIANT_CAPS_TITLING_CAPS:
      attrs = add_pango_attr (attrs, pango_attr_variant_new (PANGO_VARIANT_TITLE_CAPS));
      break;
    case SIT_CSS_FONT_VARIANT_CAPS_NORMAL:
    default:
      break;
    }

  /* OpenType features */
  {
    char *font_features = sit_css_style_compute_font_features (style);

    if (font_features)
      {
        attrs = add_pango_attr (attrs, pango_attr_font_features_new (font_features));
        g_free (font_features);
      }
  }

  /* text-transform */
  {
    PangoTextTransform transform = sit_css_style_get_pango_text_transform (style);

    if (transform != PANGO_TEXT_TRANSFORM_NONE)
      attrs = add_pango_attr (attrs, pango_attr_text_transform_new (transform));
  }

  return attrs;
}

PangoFontDescription *
sit_css_style_get_pango_font (SitCssStyle *style)
{
  PangoFontDescription *description;
  SitCssValue *v;
  char *str;

  description = pango_font_description_new ();

  v = style->font->font_family;
  if (_sit_css_array_value_get_n_values (v) > 1)
    {
      int i;
      GString *s = g_string_new ("");

      for (i = 0; i < _sit_css_array_value_get_n_values (v); i++)
        {
          if (i > 0)
            g_string_append (s, ",");
          g_string_append (s, _sit_css_string_value_get (_sit_css_array_value_get_nth (v, i)));
        }

      pango_font_description_set_family (description, s->str);
      g_string_free (s, TRUE);
    }
  else
    {
      pango_font_description_set_family (description,
                                         _sit_css_string_value_get (_sit_css_array_value_get_nth (v, 0)));
    }

  v = style->core->font_size;
  pango_font_description_set_absolute_size (description, round (sit_css_number_value_get (v, 100) * PANGO_SCALE));

  v = style->font->font_style;
  pango_font_description_set_style (description, _sit_css_font_style_value_get (v));

  v = style->font->font_weight;
  pango_font_description_set_weight (description, sit_css_number_value_get (v, 100));

  v = style->font->font_stretch;
  pango_font_description_set_stretch (description, _sit_css_font_stretch_value_get (v));

  v = style->font->font_variation_settings;
  str = sit_css_font_variations_value_get_variations (v);
  if (str)
    pango_font_description_set_variations (description, str);
  g_free (str);

  return description;
}

void
sit_css_style_lookup_symbolic_colors (SitCssStyle *style,
                                      SitRGBA      color_out[5])
{
  const char *names[5] = {
    [SIT_SYMBOLIC_COLOR_ERROR] = "error",
    [SIT_SYMBOLIC_COLOR_WARNING] = "warning",
    [SIT_SYMBOLIC_COLOR_SUCCESS] = "success",
    [SIT_SYMBOLIC_COLOR_ACCENT] = "accent",
  };

  color_out[SIT_SYMBOLIC_COLOR_FOREGROUND] = *sit_css_color_value_get_rgba (style->used->color);

  for (gsize i = 1; i < G_N_ELEMENTS (names); i++)
    {
      SitCssValue *lookup;

      lookup = sit_css_palette_value_get_color (style->used->icon_palette, names[i]);

      if (lookup)
        color_out[i] = *sit_css_color_value_get_rgba (lookup);
      else
        color_out[i] = color_out[SIT_SYMBOLIC_COLOR_FOREGROUND];
    }
}

/* Refcounted value structs */

static const int values_size[] = {
  sizeof (SitCssCoreValues),
  sizeof (SitCssBackgroundValues),
  sizeof (SitCssBorderValues),
  sizeof (SitCssIconValues),
  sizeof (SitCssOutlineValues),
  sizeof (SitCssFontValues),
  sizeof (SitCssTextDecorationValues),
  sizeof (SitCssFontVariantValues),
  sizeof (SitCssAnimationValues),
  sizeof (SitCssTransitionValues),
  sizeof (SitCssSizeValues),
  sizeof (SitCssOtherValues),
  sizeof (SitCssUsedValues)
};

#define TYPE_INDEX(type) ((type) - ((type) % 2))
#define VALUES_SIZE(type) (values_size[(type) / 2])
#define N_VALUES(type) ((VALUES_SIZE(type) - sizeof (SitCssValues)) / sizeof (SitCssValue *))

#define GET_VALUES(v) (SitCssValue **)((guint8 *)(v) + sizeof (SitCssValues))

SitCssValues *sit_css_values_ref (SitCssValues *values)
{
  values->ref_count++;

  return values;
}

static void
sit_css_values_free (SitCssValues *values)
{
  SitCssValue **v = GET_VALUES (values);

  for (int i = 0; i < N_VALUES (values->type); i++)
    {
      if (v[i])
        sit_css_value_unref (v[i]);
    }

  g_free (values);
}

void sit_css_values_unref (SitCssValues *values)
{
  if (!values)
    return;

  values->ref_count--;

  if (values->ref_count == 0)
    sit_css_values_free (values);
}

SitCssValues *
sit_css_values_copy (SitCssValues *values)
{
  SitCssValues *copy;
  SitCssValue **v, **v2;

  copy = sit_css_values_new (TYPE_INDEX (values->type));

  v = GET_VALUES (values);
  v2 = GET_VALUES (copy);

  for (int i = 0; i < N_VALUES (values->type); i++)
    {
      if (v[i])
        v2[i] = sit_css_value_ref (v[i]);
    }

  return copy;
}

SitCssValues *
sit_css_values_new (SitCssValuesType type)
{
  SitCssValues *values;

  values = (SitCssValues *) g_malloc0 (VALUES_SIZE (type));
  values->ref_count = 1;
  values->type = type;

  return values;
}

SitCssVariableValue *
sit_css_style_get_custom_property (SitCssStyle *style,
                                   int          id)
{
  if (style->variables)
    return sit_css_variable_set_lookup (style->variables, id, NULL);

  return NULL;
}

GArray *
sit_css_style_list_custom_properties (SitCssStyle *style)
{
  if (style->variables)
    return sit_css_variable_set_list_ids (style->variables);

  return NULL;
}

SitCssValue *
sit_css_style_resolve_used_value (SitCssStyle          *style,
                                  SitCssValue          *value,
                                  guint                 id,
                                  SitCssComputeContext *context)
{
  SitCssValue *used;

  switch (id)
    {
    case SIT_CSS_PROPERTY_COLOR:
      {
        SitCssValue *current;

        if (context->parent_style && context->parent_style->core->color == value)
          used = sit_css_value_ref (context->parent_style->used->color);
        else
          {
            if (context->parent_style)
              current = context->parent_style->used->color;
            else
              current = _sit_css_style_property_get_initial_value (_sit_css_style_property_lookup_by_id (SIT_CSS_PROPERTY_COLOR));

            used = sit_css_value_resolve (value, context, current);
          }
      }
      break;

    case SIT_CSS_PROPERTY_BACKGROUND_COLOR:
    case SIT_CSS_PROPERTY_TEXT_DECORATION_COLOR:
    case SIT_CSS_PROPERTY_BORDER_TOP_COLOR:
    case SIT_CSS_PROPERTY_BORDER_RIGHT_COLOR:
    case SIT_CSS_PROPERTY_BORDER_BOTTOM_COLOR:
    case SIT_CSS_PROPERTY_BORDER_LEFT_COLOR:
    case SIT_CSS_PROPERTY_OUTLINE_COLOR:
    case SIT_CSS_PROPERTY_CARET_COLOR:
    case SIT_CSS_PROPERTY_SECONDARY_CARET_COLOR:
    case SIT_CSS_PROPERTY_BOX_SHADOW:
    case SIT_CSS_PROPERTY_TEXT_SHADOW:
    case SIT_CSS_PROPERTY_ICON_SHADOW:
    case SIT_CSS_PROPERTY_ICON_PALETTE:
    case SIT_CSS_PROPERTY_BACKGROUND_IMAGE:
    case SIT_CSS_PROPERTY_ICON_SOURCE:
    case SIT_CSS_PROPERTY_BORDER_IMAGE_SOURCE:
      used = sit_css_value_resolve (value, context, style->used->color);
      break;

    default:
      return NULL;
    }

  g_assert (!sit_css_value_contains_current_color (used));

  return used;
}

static inline void
sit_css_take_value (SitCssValue **variable,
                    SitCssValue  *value)
{
  if (*variable)
    sit_css_value_unref (*variable);
  *variable = value;
}

void
sit_css_style_resolve_used_values (SitCssStyle          *style,
                                   SitCssComputeContext *context)
{
  SitCssValue **values;

  if (style->used)
    sit_css_values_unref ((SitCssValues *) style->used);

  style->used = (SitCssUsedValues *) sit_css_values_new (SIT_CSS_USED_VALUES);
  values = &style->used->color;

  for (guint i = 0; i < G_N_ELEMENTS (used_props); i++)
    {
      guint id = used_props[i];
      SitCssValue *value, *used;

      value = sit_css_style_get_computed_value (style, id);

      if (sit_css_value_contains_current_color (value))
        used = sit_css_style_resolve_used_value (style, value, id, context);
      else
        used = sit_css_value_ref (value);

      sit_css_take_value (&values[i], used);
    }
}
