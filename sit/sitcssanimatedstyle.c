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

#include "sitcssanimatedstyleprivate.h"

#include "sitcssanimationprivate.h"
#include "sitcssarrayvalueprivate.h"
#include "sitcssdynamicprivate.h"
#include "sitcssenumvalueprivate.h"
#include "sitcssinheritvalueprivate.h"
#include "sitcssinitialvalueprivate.h"
#include "sitcssnumbervalueprivate.h"
#include "sitcssshorthandpropertyprivate.h"
#include "sitcssstaticstyleprivate.h"
#include "sitcssstringvalueprivate.h"
#include "sitcssstylepropertyprivate.h"
#include "sitcsstransitionprivate.h"
#include "sitcssvaluesprivate.h"
#include "sitprivate.h"
#include "sitstyleanimationprivate.h"
#include "sitstylepropertyprivate.h"
#include "sitstyleproviderprivate.h"
#include "sitcsscustompropertypoolprivate.h"

G_DEFINE_TYPE (SitCssAnimatedStyle, sit_css_animated_style, SIT_TYPE_CSS_STYLE)


#define DEFINE_VALUES(ENUM, TYPE, NAME) \
static inline void \
sit_css_ ## NAME ## _values_recompute (SitCssAnimatedStyle   *animated, \
                                       SitCssComputeContext  *context) \
{ \
  SitCssStyle *style = (SitCssStyle *)animated; \
  int i; \
\
  for (i = 0; i < G_N_ELEMENTS (NAME ## _props); i++) \
    { \
      guint id = NAME ## _props[i]; \
      SitCssValue *original, *computed; \
\
      original = sit_css_style_get_original_value (style, id); \
      if (original == NULL) \
        continue; \
\
      if (!sit_css_value_contains_variables (original)) \
        continue; \
\
      computed = sit_css_value_compute (original, id, context); \
      if (computed == NULL) \
        continue; \
\
      sit_css_animated_style_set_animated_value (animated, id, computed); \
    } \
}

DEFINE_VALUES (CORE, Core, core)
DEFINE_VALUES (BACKGROUND, Background, background)
DEFINE_VALUES (BORDER, Border, border)
DEFINE_VALUES (ICON, Icon, icon)
DEFINE_VALUES (OUTLINE, Outline, outline)
DEFINE_VALUES (FONT, Font, font)
DEFINE_VALUES (TEXT_DECORATION, TextDecoration, text_decoration)
DEFINE_VALUES (FONT_VARIANT, FontVariant, font_variant)
DEFINE_VALUES (ANIMATION, Animation, animation)
DEFINE_VALUES (TRANSITION, Transition, transition)
DEFINE_VALUES (SIZE, Size, size)
DEFINE_VALUES (OTHER, Other, other)

static SitCssSection *
sit_css_animated_style_get_section (SitCssStyle *style,
                                    guint        id)
{
  SitCssAnimatedStyle *animated = SIT_CSS_ANIMATED_STYLE (style);

  return sit_css_style_get_section (animated->style, id);
}

static gboolean
sit_css_animated_style_is_static (SitCssStyle *style)
{
  SitCssAnimatedStyle *animated = (SitCssAnimatedStyle *)style;
  guint i;

  for (i = 0; i < animated->n_animations; i ++)
    {
      if (!_sit_style_animation_is_static (animated->animations[i]))
        return FALSE;
    }

  return TRUE;
}

static SitCssStaticStyle *
sit_css_animated_style_get_static_style (SitCssStyle *style)
{
  /* This is called a lot, so we avoid a dynamic type check here */
  SitCssAnimatedStyle *animated = (SitCssAnimatedStyle *) style;

  return (SitCssStaticStyle *)animated->style;
}

static SitCssValue *
sit_css_animated_style_get_original_value (SitCssStyle *style,
                                           guint        id)
{
  SitCssAnimatedStyle *animated = SIT_CSS_ANIMATED_STYLE (style);

  return sit_css_style_get_original_value (animated->style, id);
}

static void
sit_css_animated_style_dispose (GObject *object)
{
  SitCssAnimatedStyle *style = SIT_CSS_ANIMATED_STYLE (object);
  guint i;

  for (i = 0; i < style->n_animations; i ++)
    sit_style_animation_unref (style->animations[i]);

  style->n_animations = 0;
  g_free (style->animations);
  style->animations = NULL;

  G_OBJECT_CLASS (sit_css_animated_style_parent_class)->dispose (object);
}

static void
sit_css_animated_style_finalize (GObject *object)
{
  SitCssAnimatedStyle *style = SIT_CSS_ANIMATED_STYLE (object);

  g_object_unref (style->style);
  if (style->parent_style)
    g_object_unref (style->parent_style);
  g_object_unref (style->provider);

  G_OBJECT_CLASS (sit_css_animated_style_parent_class)->finalize (object);
}

static void
sit_css_animated_style_class_init (SitCssAnimatedStyleClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitCssStyleClass *style_class = SIT_CSS_STYLE_CLASS (klass);

  object_class->dispose = sit_css_animated_style_dispose;
  object_class->finalize = sit_css_animated_style_finalize;

  style_class->get_section = sit_css_animated_style_get_section;
  style_class->is_static = sit_css_animated_style_is_static;
  style_class->get_static_style = sit_css_animated_style_get_static_style;
  style_class->get_original_value = sit_css_animated_style_get_original_value;
}

static void
sit_css_animated_style_init (SitCssAnimatedStyle *style)
{
}

#define DEFINE_UNSHARE(TYPE, NAME) \
static inline void \
unshare_ ## NAME (SitCssAnimatedStyle *animated) \
{ \
  SitCssStyle *style = (SitCssStyle *)animated; \
  if (style->NAME == animated->style->NAME) \
    { \
      sit_css_values_unref ((SitCssValues *)style->NAME); \
      style->NAME = (TYPE *)sit_css_values_copy ((SitCssValues *)animated->style->NAME); \
    } \
}

DEFINE_UNSHARE (SitCssCoreValues, core)
DEFINE_UNSHARE (SitCssBackgroundValues, background)
DEFINE_UNSHARE (SitCssBorderValues, border)
DEFINE_UNSHARE (SitCssIconValues, icon)
DEFINE_UNSHARE (SitCssOutlineValues, outline)
DEFINE_UNSHARE (SitCssFontValues, font)
DEFINE_UNSHARE (SitCssTextDecorationValues, text_decoration)
DEFINE_UNSHARE (SitCssFontVariantValues, font_variant)
DEFINE_UNSHARE (SitCssAnimationValues, animation)
DEFINE_UNSHARE (SitCssTransitionValues, transition)
DEFINE_UNSHARE (SitCssSizeValues, size)
DEFINE_UNSHARE (SitCssOtherValues, other)

static inline void
sit_css_take_value (SitCssValue **variable,
                    SitCssValue  *value)
{
  if (*variable)
    sit_css_value_unref (*variable);
  *variable = value;
}

void
sit_css_animated_style_set_animated_value (SitCssAnimatedStyle *animated,
                                           guint                id,
                                           SitCssValue         *value)
{
  SitCssStyle *style = (SitCssStyle *)animated;

  sit_internal_return_if_fail (SIT_IS_CSS_ANIMATED_STYLE (style));
  sit_internal_return_if_fail (value != NULL);

  switch (id)
    {
    case SIT_CSS_PROPERTY_COLOR:
      unshare_core (animated);
      sit_css_take_value (&style->core->color, value);
      break;
    case SIT_CSS_PROPERTY_DPI:
      unshare_core (animated);
      sit_css_take_value (&style->core->dpi, value);
      break;
    case SIT_CSS_PROPERTY_FONT_SIZE:
      unshare_core (animated);
      sit_css_take_value (&style->core->font_size, value);
      break;
    case SIT_CSS_PROPERTY_ICON_PALETTE:
      unshare_core (animated);
      sit_css_take_value (&style->core->icon_palette, value);
      break;
    case SIT_CSS_PROPERTY_BACKGROUND_COLOR:
      unshare_background (animated);
      sit_css_take_value (&style->background->background_color, value);
      break;
    case SIT_CSS_PROPERTY_FONT_FAMILY:
      unshare_font (animated);
      sit_css_take_value (&style->font->font_family, value);
      break;
    case SIT_CSS_PROPERTY_FONT_STYLE:
      unshare_font (animated);
      sit_css_take_value (&style->font->font_style, value);
      break;
    case SIT_CSS_PROPERTY_FONT_WEIGHT:
      unshare_font (animated);
      sit_css_take_value (&style->font->font_weight, value);
      break;
    case SIT_CSS_PROPERTY_FONT_STRETCH:
      unshare_font (animated);
      sit_css_take_value (&style->font->font_stretch, value);
      break;
    case SIT_CSS_PROPERTY_LETTER_SPACING:
      unshare_font (animated);
      sit_css_take_value (&style->font->letter_spacing, value);
      break;
    case SIT_CSS_PROPERTY_LINE_HEIGHT:
      unshare_font (animated);
      sit_css_take_value (&style->font->line_height, value);
      break;
    case SIT_CSS_PROPERTY_TEXT_DECORATION_LINE:
      unshare_text_decoration (animated);
      sit_css_take_value (&style->text_decoration->text_decoration_line, value);
      break;
    case SIT_CSS_PROPERTY_TEXT_DECORATION_COLOR:
      unshare_text_decoration (animated);
      sit_css_take_value (&style->text_decoration->text_decoration_color, value);
      break;
    case SIT_CSS_PROPERTY_TEXT_DECORATION_STYLE:
      unshare_text_decoration (animated);
      sit_css_take_value (&style->text_decoration->text_decoration_style, value);
      break;
    case SIT_CSS_PROPERTY_TEXT_TRANSFORM:
      unshare_font_variant (animated);
      sit_css_take_value (&style->font_variant->text_transform, value);
      break;
    case SIT_CSS_PROPERTY_FONT_KERNING:
      unshare_font_variant (animated);
      sit_css_take_value (&style->font_variant->font_kerning, value);
      break;
    case SIT_CSS_PROPERTY_FONT_VARIANT_LIGATURES:
      unshare_font_variant (animated);
      sit_css_take_value (&style->font_variant->font_variant_ligatures, value);
      break;
    case SIT_CSS_PROPERTY_FONT_VARIANT_POSITION:
      unshare_font_variant (animated);
      sit_css_take_value (&style->font_variant->font_variant_position, value);
      break;
    case SIT_CSS_PROPERTY_FONT_VARIANT_CAPS:
      unshare_font_variant (animated);
      sit_css_take_value (&style->font_variant->font_variant_caps, value);
      break;
    case SIT_CSS_PROPERTY_FONT_VARIANT_NUMERIC:
      unshare_font_variant (animated);
      sit_css_take_value (&style->font_variant->font_variant_numeric, value);
      break;
    case SIT_CSS_PROPERTY_FONT_VARIANT_ALTERNATES:
      unshare_font_variant (animated);
      sit_css_take_value (&style->font_variant->font_variant_alternates, value);
      break;
    case SIT_CSS_PROPERTY_FONT_VARIANT_EAST_ASIAN:
      unshare_font_variant (animated);
      sit_css_take_value (&style->font_variant->font_variant_east_asian, value);
      break;
    case SIT_CSS_PROPERTY_TEXT_SHADOW:
      unshare_font (animated);
      sit_css_take_value (&style->font->text_shadow, value);
      break;
    case SIT_CSS_PROPERTY_BOX_SHADOW:
      unshare_background (animated);
      sit_css_take_value (&style->background->box_shadow, value);
      break;
    case SIT_CSS_PROPERTY_MARGIN_TOP:
      unshare_size (animated);
      sit_css_take_value (&style->size->margin_top, value);
      break;
    case SIT_CSS_PROPERTY_MARGIN_LEFT:
      unshare_size (animated);
      sit_css_take_value (&style->size->margin_left, value);
      break;
    case SIT_CSS_PROPERTY_MARGIN_BOTTOM:
      unshare_size (animated);
      sit_css_take_value (&style->size->margin_bottom, value);
      break;
    case SIT_CSS_PROPERTY_MARGIN_RIGHT:
      unshare_size (animated);
      sit_css_take_value (&style->size->margin_right, value);
      break;
    case SIT_CSS_PROPERTY_PADDING_TOP:
      unshare_size (animated);
      sit_css_take_value (&style->size->padding_top, value);
      break;
    case SIT_CSS_PROPERTY_PADDING_LEFT:
      unshare_size (animated);
      sit_css_take_value (&style->size->padding_left, value);
      break;
    case SIT_CSS_PROPERTY_PADDING_BOTTOM:
      unshare_size (animated);
      sit_css_take_value (&style->size->padding_bottom, value);
      break;
    case SIT_CSS_PROPERTY_PADDING_RIGHT:
      unshare_size (animated);
      sit_css_take_value (&style->size->padding_right, value);
      break;
    case SIT_CSS_PROPERTY_BORDER_TOP_STYLE:
      unshare_border (animated);
      sit_css_take_value (&style->border->border_top_style, value);
      break;
    case SIT_CSS_PROPERTY_BORDER_TOP_WIDTH:
      unshare_border (animated);
      sit_css_take_value (&style->border->border_top_width, value);
      break;
    case SIT_CSS_PROPERTY_BORDER_LEFT_STYLE:
      unshare_border (animated);
      sit_css_take_value (&style->border->border_left_style, value);
      break;
    case SIT_CSS_PROPERTY_BORDER_LEFT_WIDTH:
      unshare_border (animated);
      sit_css_take_value (&style->border->border_left_width, value);
      break;
    case SIT_CSS_PROPERTY_BORDER_BOTTOM_STYLE:
      unshare_border (animated);
      sit_css_take_value (&style->border->border_bottom_style, value);
      break;
    case SIT_CSS_PROPERTY_BORDER_BOTTOM_WIDTH:
      unshare_border (animated);
      sit_css_take_value (&style->border->border_bottom_width, value);
      break;
    case SIT_CSS_PROPERTY_BORDER_RIGHT_STYLE:
      unshare_border (animated);
      sit_css_take_value (&style->border->border_right_style, value);
      break;
    case SIT_CSS_PROPERTY_BORDER_RIGHT_WIDTH:
      unshare_border (animated);
      sit_css_take_value (&style->border->border_right_width, value);
      break;
    case SIT_CSS_PROPERTY_BORDER_TOP_LEFT_RADIUS:
      unshare_border (animated);
      sit_css_take_value (&style->border->border_top_left_radius, value);
      break;
    case SIT_CSS_PROPERTY_BORDER_TOP_RIGHT_RADIUS:
      unshare_border (animated);
      sit_css_take_value (&style->border->border_top_right_radius, value);
      break;
    case SIT_CSS_PROPERTY_BORDER_BOTTOM_RIGHT_RADIUS:
      unshare_border (animated);
      sit_css_take_value (&style->border->border_bottom_right_radius, value);
      break;
    case SIT_CSS_PROPERTY_BORDER_BOTTOM_LEFT_RADIUS:
      unshare_border (animated);
      sit_css_take_value (&style->border->border_bottom_left_radius, value);
      break;
    case SIT_CSS_PROPERTY_OUTLINE_STYLE:
      unshare_outline (animated);
      sit_css_take_value (&style->outline->outline_style, value);
      break;
    case SIT_CSS_PROPERTY_OUTLINE_WIDTH:
      unshare_outline (animated);
      sit_css_take_value (&style->outline->outline_width, value);
      break;
    case SIT_CSS_PROPERTY_OUTLINE_OFFSET:
      unshare_outline (animated);
      sit_css_take_value (&style->outline->outline_offset, value);
      break;
    case SIT_CSS_PROPERTY_BACKGROUND_CLIP:
      unshare_background (animated);
      sit_css_take_value (&style->background->background_clip, value);
      break;
    case SIT_CSS_PROPERTY_BACKGROUND_ORIGIN:
      unshare_background (animated);
      sit_css_take_value (&style->background->background_origin, value);
      break;
    case SIT_CSS_PROPERTY_BACKGROUND_SIZE:
      unshare_background (animated);
      sit_css_take_value (&style->background->background_size, value);
      break;
    case SIT_CSS_PROPERTY_BACKGROUND_POSITION:
      unshare_background (animated);
      sit_css_take_value (&style->background->background_position, value);
      break;
    case SIT_CSS_PROPERTY_BORDER_TOP_COLOR:
      unshare_border (animated);
      sit_css_take_value (&style->border->border_top_color, value);
      break;
    case SIT_CSS_PROPERTY_BORDER_RIGHT_COLOR:
      unshare_border (animated);
      sit_css_take_value (&style->border->border_right_color, value);
      break;
    case SIT_CSS_PROPERTY_BORDER_BOTTOM_COLOR:
      unshare_border (animated);
      sit_css_take_value (&style->border->border_bottom_color, value);
      break;
    case SIT_CSS_PROPERTY_BORDER_LEFT_COLOR:
      unshare_border (animated);
      sit_css_take_value (&style->border->border_left_color, value);
      break;
    case SIT_CSS_PROPERTY_OUTLINE_COLOR:
      unshare_outline (animated);
      sit_css_take_value (&style->outline->outline_color, value);
      break;
    case SIT_CSS_PROPERTY_BACKGROUND_REPEAT:
      unshare_background (animated);
      sit_css_take_value (&style->background->background_repeat, value);
      break;
    case SIT_CSS_PROPERTY_BACKGROUND_IMAGE:
      unshare_background (animated);
      sit_css_take_value (&style->background->background_image, value);
      break;
    case SIT_CSS_PROPERTY_BACKGROUND_BLEND_MODE:
      unshare_background (animated);
      sit_css_take_value (&style->background->background_blend_mode, value);
      break;
    case SIT_CSS_PROPERTY_BORDER_IMAGE_SOURCE:
      unshare_border (animated);
      sit_css_take_value (&style->border->border_image_source, value);
      break;
    case SIT_CSS_PROPERTY_BORDER_IMAGE_REPEAT:
      unshare_border (animated);
      sit_css_take_value (&style->border->border_image_repeat, value);
      break;
    case SIT_CSS_PROPERTY_BORDER_IMAGE_SLICE:
      unshare_border (animated);
      sit_css_take_value (&style->border->border_image_slice, value);
      break;
    case SIT_CSS_PROPERTY_BORDER_IMAGE_WIDTH:
      unshare_border (animated);
      sit_css_take_value (&style->border->border_image_width, value);
      break;
    case SIT_CSS_PROPERTY_ICON_SOURCE:
      unshare_other (animated);
      sit_css_take_value (&style->other->icon_source, value);
      break;
    case SIT_CSS_PROPERTY_ICON_SIZE:
      unshare_icon (animated);
      sit_css_take_value (&style->icon->icon_size, value);
      break;
    case SIT_CSS_PROPERTY_ICON_SHADOW:
      unshare_icon (animated);
      sit_css_take_value (&style->icon->icon_shadow, value);
      break;
    case SIT_CSS_PROPERTY_ICON_STYLE:
      unshare_icon (animated);
      sit_css_take_value (&style->icon->icon_style, value);
      break;
    case SIT_CSS_PROPERTY_ICON_TRANSFORM:
      unshare_other (animated);
      sit_css_take_value (&style->other->icon_transform, value);
      break;
    case SIT_CSS_PROPERTY_ICON_FILTER:
      unshare_other (animated);
      sit_css_take_value (&style->other->icon_filter, value);
      break;
    case SIT_CSS_PROPERTY_ICON_WEIGHT:
      unshare_icon (animated);
      sit_css_take_value (&style->icon->icon_weight, value);
      break;
    case SIT_CSS_PROPERTY_BORDER_SPACING:
      unshare_size (animated);
      sit_css_take_value (&style->size->border_spacing, value);
      break;
    case SIT_CSS_PROPERTY_TRANSFORM:
      unshare_other (animated);
      sit_css_take_value (&style->other->transform, value);
      break;
    case SIT_CSS_PROPERTY_TRANSFORM_ORIGIN:
      unshare_other (animated);
      sit_css_take_value (&style->other->transform_origin, value);
      break;
    case SIT_CSS_PROPERTY_MIN_WIDTH:
      unshare_size (animated);
      sit_css_take_value (&style->size->min_width, value);
      break;
    case SIT_CSS_PROPERTY_MIN_HEIGHT:
      unshare_size (animated);
      sit_css_take_value (&style->size->min_height, value);
      break;
    case SIT_CSS_PROPERTY_TRANSITION_PROPERTY:
      unshare_transition (animated);
      sit_css_take_value (&style->transition->transition_property, value);
      break;
    case SIT_CSS_PROPERTY_TRANSITION_DURATION:
      unshare_transition (animated);
      sit_css_take_value (&style->transition->transition_duration, value);
      break;
    case SIT_CSS_PROPERTY_TRANSITION_TIMING_FUNCTION:
      unshare_transition (animated);
      sit_css_take_value (&style->transition->transition_timing_function, value);
      break;
    case SIT_CSS_PROPERTY_TRANSITION_DELAY:
      unshare_transition (animated);
      sit_css_take_value (&style->transition->transition_delay, value);
      break;
    case SIT_CSS_PROPERTY_ANIMATION_NAME:
      unshare_animation (animated);
      sit_css_take_value (&style->animation->animation_name, value);
      break;
    case SIT_CSS_PROPERTY_ANIMATION_DURATION:
      unshare_animation (animated);
      sit_css_take_value (&style->animation->animation_duration, value);
      break;
    case SIT_CSS_PROPERTY_ANIMATION_TIMING_FUNCTION:
      unshare_animation (animated);
      sit_css_take_value (&style->animation->animation_timing_function, value);
      break;
    case SIT_CSS_PROPERTY_ANIMATION_ITERATION_COUNT:
      unshare_animation (animated);
      sit_css_take_value (&style->animation->animation_iteration_count, value);
      break;
    case SIT_CSS_PROPERTY_ANIMATION_DIRECTION:
      unshare_animation (animated);
      sit_css_take_value (&style->animation->animation_direction, value);
      break;
    case SIT_CSS_PROPERTY_ANIMATION_PLAY_STATE:
      unshare_animation (animated);
      sit_css_take_value (&style->animation->animation_play_state, value);
      break;
    case SIT_CSS_PROPERTY_ANIMATION_DELAY:
      unshare_animation (animated);
      sit_css_take_value (&style->animation->animation_delay, value);
      break;
    case SIT_CSS_PROPERTY_ANIMATION_FILL_MODE:
      unshare_animation (animated);
      sit_css_take_value (&style->animation->animation_fill_mode, value);
      break;
    case SIT_CSS_PROPERTY_OPACITY:
      unshare_other (animated);
      sit_css_take_value (&style->other->opacity, value);
      break;
    case SIT_CSS_PROPERTY_BACKDROP_FILTER:
      unshare_other (animated);
      sit_css_take_value (&style->other->backdrop_filter, value);
      break;
    case SIT_CSS_PROPERTY_FILTER:
      unshare_other (animated);
      sit_css_take_value (&style->other->filter, value);
      break;
    case SIT_CSS_PROPERTY_CARET_COLOR:
      unshare_font (animated);
      sit_css_take_value (&style->font->caret_color, value);
      break;
    case SIT_CSS_PROPERTY_SECONDARY_CARET_COLOR:
      unshare_font (animated);
      sit_css_take_value (&style->font->secondary_caret_color, value);
      break;
    case SIT_CSS_PROPERTY_FONT_FEATURE_SETTINGS:
      unshare_font (animated);
      sit_css_take_value (&style->font->font_feature_settings, value);
      break;
    case SIT_CSS_PROPERTY_FONT_VARIATION_SETTINGS:
      unshare_font (animated);
      sit_css_take_value (&style->font->font_variation_settings, value);
      break;

    default:
      g_assert_not_reached ();
      break;
    }
}

SitCssValue *
sit_css_animated_style_get_intrinsic_value (SitCssAnimatedStyle *style,
                                            guint                id)
{
  return sit_css_style_get_value (style->style, id);
}

gboolean
sit_css_animated_style_set_animated_custom_value (SitCssAnimatedStyle *animated,
                                                  int                  id,
                                                  SitCssVariableValue *value)
{
  SitCssStyle *style = (SitCssStyle *)animated;
  SitCssVariableValue *old_value;

  sit_internal_return_val_if_fail (SIT_IS_CSS_ANIMATED_STYLE (style), FALSE);
  sit_internal_return_val_if_fail (value != NULL, FALSE);

  old_value = sit_css_style_get_custom_property (style, id);
  if (sit_css_variable_value_equal (old_value, value))
    return FALSE;

  if (style->variables == NULL)
    {
      style->variables = sit_css_variable_set_new ();
      if (animated->parent_style)
        sit_css_variable_set_set_parent (style->variables,
                                         animated->parent_style->variables);
    }
  else if (style->variables == animated->style->variables)
    {
      sit_css_variable_set_unref (style->variables);
      style->variables = sit_css_variable_set_copy (animated->style->variables);
    }

  sit_css_variable_set_add (style->variables, id, value);

  return TRUE;
}

void
sit_css_animated_style_recompute (SitCssAnimatedStyle *style)
{
  SitCssComputeContext context = { NULL, };
  SitCssValue *shorthands[SIT_CSS_SHORTHAND_PROPERTY_N_PROPERTIES] = { NULL, };

  context.provider = style->provider;
  context.style = (SitCssStyle *) style;
  context.parent_style = style->parent_style;
  context.variables = NULL;
  context.shorthands = shorthands;

  sit_css_core_values_recompute (style, &context);
  sit_css_background_values_recompute (style, &context);
  sit_css_border_values_recompute (style, &context);
  sit_css_icon_values_recompute (style, &context);
  sit_css_outline_values_recompute (style, &context);
  sit_css_font_values_recompute (style, &context);
  sit_css_text_decoration_values_recompute (style, &context);
  sit_css_font_variant_values_recompute (style, &context);
  sit_css_animation_values_recompute (style, &context);
  sit_css_transition_values_recompute (style, &context);
  sit_css_size_values_recompute (style, &context);
  sit_css_other_values_recompute (style, &context);

  for (unsigned int i = 0; i < SIT_CSS_SHORTHAND_PROPERTY_N_PROPERTIES; i++)
    {
      if (shorthands[i])
        sit_css_value_unref (shorthands[i]);
    }
}

SitCssVariableValue *
sit_css_animated_style_get_intrinsic_custom_value (SitCssAnimatedStyle *style,
                                                   int                  id)
{
  return sit_css_style_get_custom_property (style->style, id);
}

static GPtrArray *
sit_css_animated_style_create_dynamic (GPtrArray   *animations,
                                       SitCssStyle *style,
                                       gint64       timestamp)
{
  guint i;

  /* XXX: Check animations if they have dynamic values */

  for (i = 0; i < SIT_CSS_PROPERTY_N_PROPERTIES; i++)
    {
      if (sit_css_value_is_dynamic (sit_css_style_get_value (style, i)))
        {
          if (!animations)
            animations = g_ptr_array_new ();

          g_ptr_array_insert (animations, 0, sit_css_dynamic_new (timestamp));
          break;
        }
    }

  return animations;
}

/* TRANSITIONS */

typedef struct _TransitionInfo TransitionInfo;
struct _TransitionInfo {
  guint index;                  /* index into value arrays */
  gboolean pending;             /* TRUE if we still need to handle it */
};

static void
transition_info_add (TransitionInfo    infos[SIT_CSS_PROPERTY_N_PROPERTIES],
                     SitStyleProperty *property,
                     guint             index)
{
  if (SIT_IS_CSS_SHORTHAND_PROPERTY (property))
    {
      SitCssShorthandProperty *shorthand = (SitCssShorthandProperty *) property;
      guint len = _sit_css_shorthand_property_get_n_subproperties (shorthand);
      guint i;

      for (i = 0; i < len; i++)
        {
          SitCssStyleProperty *prop = _sit_css_shorthand_property_get_subproperty (shorthand, i);
          guint id;

          if (!_sit_css_style_property_is_animated ((SitCssStyleProperty *) prop))
            continue;

          id = _sit_css_style_property_get_id ((SitCssStyleProperty *) prop);
          infos[id].index = index;
          infos[id].pending = TRUE;
        }
    }
  else
    {
      guint id;

      if (!_sit_css_style_property_is_animated ((SitCssStyleProperty *) property))
        return;

      id = _sit_css_style_property_get_id ((SitCssStyleProperty *) property);
      g_assert (id < SIT_CSS_PROPERTY_N_PROPERTIES);
      infos[id].index = index;
      infos[id].pending = TRUE;
    }
}

static void
transition_infos_set (TransitionInfo  infos[SIT_CSS_PROPERTY_N_PROPERTIES],
                      SitCssValue    *transitions)
{
  guint i;

  for (i = 0; i < _sit_css_array_value_get_n_values (transitions); i++)
    {
      SitStyleProperty *property;
      SitCssValue *prop_value;

      prop_value = _sit_css_array_value_get_nth (transitions, i);
      if (g_ascii_strcasecmp (_sit_css_ident_value_get (prop_value), "all") == 0)
        {
          const guint len = _sit_css_style_property_get_n_properties ();
          guint j;

          for (j = 0; j < len; j++)
            {
              property = (SitStyleProperty *)_sit_css_style_property_lookup_by_id (j);
              transition_info_add (infos, property, i);
            }
        }
      else
        {
          property = _sit_style_property_lookup (_sit_css_ident_value_get (prop_value));
          if (property)
            transition_info_add (infos, property, i);
        }
    }
}

static SitStyleAnimation *
sit_css_animated_style_find_transition (SitCssAnimatedStyle *style,
                                        guint                property_id)
{
  guint i;

  for (i = 0; i < style->n_animations; i ++)
    {
      SitStyleAnimation *animation = style->animations[i];

      if (!_sit_css_transition_is_transition (animation))
        continue;

      if (_sit_css_transition_get_property ((SitCssTransition *)animation) == property_id)
        return animation;
    }

  return NULL;
}

static GPtrArray *
sit_css_animated_style_create_css_transitions (GPtrArray   *animations,
                                               SitCssStyle *base_style,
                                               gint64       timestamp,
                                               SitCssStyle *source)
{
  TransitionInfo transitions[SIT_CSS_PROPERTY_N_PROPERTIES] = { { 0, } };
  SitCssValue *durations, *delays, *timing_functions;
  gboolean source_is_animated;
  guint i;

  durations = base_style->transition->transition_duration;
  delays = base_style->transition->transition_delay;
  timing_functions = base_style->transition->transition_timing_function;

  if (_sit_css_array_value_get_n_values (durations) == 1 &&
      _sit_css_array_value_get_n_values (delays) == 1 &&
      sit_css_number_value_get (_sit_css_array_value_get_nth (durations, 0), 100) +
      sit_css_number_value_get (_sit_css_array_value_get_nth (delays, 0), 100) == 0)
    return animations;

  transition_infos_set (transitions, base_style->transition->transition_property);

  source_is_animated = SIT_IS_CSS_ANIMATED_STYLE (source);
  for (i = 0; i < SIT_CSS_PROPERTY_N_PROPERTIES; i++)
    {
      SitStyleAnimation *animation;
      SitCssValue *start, *end;
      double duration, delay;

      if (!transitions[i].pending)
        continue;

      duration = sit_css_number_value_get (_sit_css_array_value_get_nth (durations, transitions[i].index), 100);
      delay = sit_css_number_value_get (_sit_css_array_value_get_nth (delays, transitions[i].index), 100);
      if (duration + delay == 0.0)
        continue;

      if (source_is_animated)
        {
          start = sit_css_animated_style_get_intrinsic_value ((SitCssAnimatedStyle *)source, i);
          end = sit_css_style_get_value (base_style, i);

          if (sit_css_value_equal (start, end))
            {
              animation = sit_css_animated_style_find_transition ((SitCssAnimatedStyle *)source, i);
              if (animation)
                {
                  animation = _sit_style_animation_advance (animation, timestamp);
                  if (!animations)
                    animations = g_ptr_array_new ();

                  g_ptr_array_add (animations, animation);
                }

              continue;
            }
        }

      if (sit_css_value_equal (sit_css_style_get_value (source, i),
                               sit_css_style_get_value (base_style, i)))
        continue;

      animation = _sit_css_transition_new (i,
                                           sit_css_style_get_value (source, i),
                                           _sit_css_array_value_get_nth (timing_functions, i),
                                           timestamp,
                                           duration * G_USEC_PER_SEC,
                                           delay * G_USEC_PER_SEC);
      if (!animations)
        animations = g_ptr_array_new ();

      g_ptr_array_add (animations, animation);
    }

  return animations;
}

static SitStyleAnimation *
sit_css_animated_style_find_animation (SitStyleAnimation **animations,
                                       guint               n_animations,
                                       const char         *name)
{
  guint i;

  for (i = 0; i < n_animations; i ++)
    {
      SitStyleAnimation *animation = animations[i];

      if (!_sit_css_animation_is_animation (animation))
        continue;

      if (g_str_equal (_sit_css_animation_get_name ((SitCssAnimation *)animation), name))
        return animation;
    }

  return NULL;
}

static GPtrArray *
sit_css_animated_style_create_css_animations (GPtrArray        *animations,
                                              SitCssStyle      *base_style,
                                              gint64            timestamp,
                                              SitStyleProvider *provider,
                                              SitCssStyle      *source)
{
  SitCssValue *durations, *delays, *timing_functions, *animation_names;
  SitCssValue *iteration_counts, *directions, *play_states, *fill_modes;
  gboolean source_is_animated;
  guint i;

  animation_names = base_style->animation->animation_name;

  if (_sit_css_array_value_get_n_values (animation_names) == 1)
    {
      const char *name = _sit_css_ident_value_get (_sit_css_array_value_get_nth (animation_names, 0));

      if (g_ascii_strcasecmp (name, "none") == 0)
        return animations;
    }

  durations = base_style->animation->animation_duration;
  delays = base_style->animation->animation_delay;
  timing_functions = base_style->animation->animation_timing_function;
  iteration_counts = base_style->animation->animation_iteration_count;
  directions = base_style->animation->animation_direction;
  play_states = base_style->animation->animation_play_state;
  fill_modes = base_style->animation->animation_fill_mode;
  source_is_animated = SIT_IS_CSS_ANIMATED_STYLE (source);

  for (i = 0; i < _sit_css_array_value_get_n_values (animation_names); i++)
    {
      SitStyleAnimation *animation = NULL;
      SitCssKeyframes *keyframes;
      const char *name;

      name = _sit_css_ident_value_get (_sit_css_array_value_get_nth (animation_names, i));
      if (g_ascii_strcasecmp (name, "none") == 0)
        continue;

      if (animations)
        animation = sit_css_animated_style_find_animation ((SitStyleAnimation **)animations->pdata, animations->len, name);

      if (animation)
        continue;

      if (source_is_animated)
        animation = sit_css_animated_style_find_animation ((SitStyleAnimation **)SIT_CSS_ANIMATED_STYLE (source)->animations,
                                                           SIT_CSS_ANIMATED_STYLE (source)->n_animations,
                                                           name);

      if (animation)
        {
          animation = _sit_css_animation_advance_with_play_state ((SitCssAnimation *)animation,
                                                                  timestamp,
                                                                  _sit_css_play_state_value_get (_sit_css_array_value_get_nth (play_states, i)));
        }
      else
        {
          keyframes = sit_style_provider_get_keyframes (provider, name);
          if (keyframes == NULL)
            continue;

          animation = _sit_css_animation_new (name,
                                              keyframes,
                                              timestamp,
                                              sit_css_number_value_get (_sit_css_array_value_get_nth (delays, i), 100) * G_USEC_PER_SEC,
                                              sit_css_number_value_get (_sit_css_array_value_get_nth (durations, i), 100) * G_USEC_PER_SEC,
                                              _sit_css_array_value_get_nth (timing_functions, i),
                                              _sit_css_direction_value_get (_sit_css_array_value_get_nth (directions, i)),
                                              _sit_css_play_state_value_get (_sit_css_array_value_get_nth (play_states, i)),
                                              _sit_css_fill_mode_value_get (_sit_css_array_value_get_nth (fill_modes, i)),
                                              sit_css_number_value_get (_sit_css_array_value_get_nth (iteration_counts, i), 100));
        }

      if (!animations)
        animations = g_ptr_array_sized_new (16);

      g_ptr_array_add (animations, animation);
    }

  return animations;
}

/* PUBLIC API */

static void
sit_css_animated_style_apply_animations (SitCssAnimatedStyle *style)
{
  SitCssComputeContext context;

  for (guint i = 0; i < style->n_animations; i ++)
    {
      SitStyleAnimation *animation = style->animations[i];

      _sit_style_animation_apply_values (animation, style);
    }

  context.provider = style->provider;
  context.style = (SitCssStyle *) style;
  context.parent_style = style->parent_style;
  context.variables = NULL;
  context.shorthands = NULL;

  sit_css_style_resolve_used_values ((SitCssStyle *) style, &context);
}

SitCssStyle *
sit_css_animated_style_new (SitCssStyle      *base_style,
                            SitCssStyle      *parent_style,
                            gint64            timestamp,
                            SitStyleProvider *provider,
                            SitCssStyle      *previous_style)
{
  SitCssAnimatedStyle *result;
  SitCssStyle *style;
  GPtrArray *animations = NULL;

  sit_internal_return_val_if_fail (SIT_IS_CSS_STYLE (base_style), NULL);
  sit_internal_return_val_if_fail (parent_style == NULL || SIT_IS_CSS_STYLE (parent_style), NULL);
  sit_internal_return_val_if_fail (SIT_IS_STYLE_PROVIDER (provider), NULL);
  sit_internal_return_val_if_fail (previous_style == NULL || SIT_IS_CSS_STYLE (previous_style), NULL);

  if (timestamp == 0)
    return g_object_ref (base_style);

  if (previous_style != NULL)
    animations = sit_css_animated_style_create_css_transitions (animations, base_style, timestamp, previous_style);

  animations = sit_css_animated_style_create_css_animations (animations, base_style, timestamp, provider, previous_style);
  animations = sit_css_animated_style_create_dynamic (animations, base_style, timestamp);

  if (animations == NULL)
    return g_object_ref (base_style);

  result = g_object_new (SIT_TYPE_CSS_ANIMATED_STYLE, NULL);

  result->style = g_object_ref (base_style);
  if (parent_style)
    result->parent_style = g_object_ref (parent_style);
  result->provider = g_object_ref (provider);
  result->current_time = timestamp;
  result->n_animations = animations->len;
  result->animations = g_ptr_array_free (animations, FALSE);

  style = (SitCssStyle *)result;
  style->core = (SitCssCoreValues *)sit_css_values_ref ((SitCssValues *)base_style->core);
  style->background = (SitCssBackgroundValues *)sit_css_values_ref ((SitCssValues *)base_style->background);
  style->border = (SitCssBorderValues *)sit_css_values_ref ((SitCssValues *)base_style->border);
  style->icon = (SitCssIconValues *)sit_css_values_ref ((SitCssValues *)base_style->icon);
  style->outline = (SitCssOutlineValues *)sit_css_values_ref ((SitCssValues *)base_style->outline);
  style->font = (SitCssFontValues *)sit_css_values_ref ((SitCssValues *)base_style->font);
  style->text_decoration = (SitCssTextDecorationValues *)sit_css_values_ref ((SitCssValues *)base_style->text_decoration);
  style->font_variant = (SitCssFontVariantValues *)sit_css_values_ref ((SitCssValues *)base_style->font_variant);
  style->animation = (SitCssAnimationValues *)sit_css_values_ref ((SitCssValues *)base_style->animation);
  style->transition = (SitCssTransitionValues *)sit_css_values_ref ((SitCssValues *)base_style->transition);
  style->size = (SitCssSizeValues *)sit_css_values_ref ((SitCssValues *)base_style->size);
  style->other = (SitCssOtherValues *)sit_css_values_ref ((SitCssValues *)base_style->other);
  style->used = (SitCssUsedValues *)sit_css_values_ref ((SitCssValues *)base_style->used);
  if (base_style->variables)
    style->variables = sit_css_variable_set_ref (base_style->variables);

  sit_css_animated_style_apply_animations (result);

  return SIT_CSS_STYLE (result);
}

SitCssStyle *
sit_css_animated_style_new_advance (SitCssAnimatedStyle *source,
                                    SitCssStyle         *base_style,
                                    SitCssStyle         *parent_style,
                                    gint64               timestamp,
                                    SitStyleProvider    *provider)
{
  SitCssAnimatedStyle *result;
  SitCssStyle *style;
  GPtrArray *animations;
  guint i;

  sit_internal_return_val_if_fail (SIT_IS_CSS_ANIMATED_STYLE (source), NULL);
  sit_internal_return_val_if_fail (SIT_IS_CSS_STYLE (base_style), NULL);
  sit_internal_return_val_if_fail (parent_style == NULL || SIT_IS_CSS_STYLE (parent_style), NULL);
  sit_internal_return_val_if_fail (SIT_IS_STYLE_PROVIDER (provider), NULL);

  if (timestamp == 0)
    return g_object_ref (source->style);

  if (timestamp == source->current_time)
    return g_object_ref (SIT_CSS_STYLE (source));

  sit_internal_return_val_if_fail (timestamp > source->current_time, NULL);

  animations = NULL;
  for (i = 0; i < source->n_animations; i ++)
    {
      SitStyleAnimation *animation = source->animations[i];

      if (_sit_style_animation_is_finished (animation))
        continue;

      if (!animations)
        animations = g_ptr_array_sized_new (16);

      animation = _sit_style_animation_advance (animation, timestamp);
      g_ptr_array_add (animations, animation);
    }

  if (animations == NULL)
    return g_object_ref (source->style);

  result = g_object_new (SIT_TYPE_CSS_ANIMATED_STYLE, NULL);

  result->style = g_object_ref (base_style);
  if (parent_style)
    result->parent_style = g_object_ref (parent_style);
  result->provider = g_object_ref (provider);
  result->current_time = timestamp;
  result->n_animations = animations->len;
  result->animations = g_ptr_array_free (animations, FALSE);

  style = (SitCssStyle *)result;
  style->core = (SitCssCoreValues *)sit_css_values_ref ((SitCssValues *)base_style->core);
  style->background = (SitCssBackgroundValues *)sit_css_values_ref ((SitCssValues *)base_style->background);
  style->border = (SitCssBorderValues *)sit_css_values_ref ((SitCssValues *)base_style->border);
  style->icon = (SitCssIconValues *)sit_css_values_ref ((SitCssValues *)base_style->icon);
  style->outline = (SitCssOutlineValues *)sit_css_values_ref ((SitCssValues *)base_style->outline);
  style->font = (SitCssFontValues *)sit_css_values_ref ((SitCssValues *)base_style->font);
  style->text_decoration = (SitCssTextDecorationValues *)sit_css_values_ref ((SitCssValues *)base_style->text_decoration);
  style->font_variant = (SitCssFontVariantValues *)sit_css_values_ref ((SitCssValues *)base_style->font_variant);
  style->animation = (SitCssAnimationValues *)sit_css_values_ref ((SitCssValues *)base_style->animation);
  style->transition = (SitCssTransitionValues *)sit_css_values_ref ((SitCssValues *)base_style->transition);
  style->size = (SitCssSizeValues *)sit_css_values_ref ((SitCssValues *)base_style->size);
  style->other = (SitCssOtherValues *)sit_css_values_ref ((SitCssValues *)base_style->other);
  style->used = (SitCssUsedValues *)sit_css_values_ref ((SitCssValues *)base_style->used);
  if (base_style->variables)
    style->variables = sit_css_variable_set_ref (base_style->variables);

  sit_css_animated_style_apply_animations (result);

  return SIT_CSS_STYLE (result);
}

SitCssStyle *
sit_css_animated_style_get_base_style (SitCssAnimatedStyle *style)
{
  sit_internal_return_val_if_fail (SIT_IS_CSS_ANIMATED_STYLE (style), NULL);

  return style->style;
}

SitCssStyle *
sit_css_animated_style_get_parent_style (SitCssAnimatedStyle *style)
{
  sit_internal_return_val_if_fail (SIT_IS_CSS_ANIMATED_STYLE (style), NULL);

  return style->parent_style;
}

SitStyleProvider *
sit_css_animated_style_get_provider (SitCssAnimatedStyle *style)
{
  sit_internal_return_val_if_fail (SIT_IS_CSS_ANIMATED_STYLE (style), NULL);

  return style->provider;
}
