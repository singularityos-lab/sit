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

#include "sitcssstaticstyleprivate.h"

#include "sitcssanimationprivate.h"
#include "sitcssarrayvalueprivate.h"
#include "sitcssenumvalueprivate.h"
#include "sitcssinheritvalueprivate.h"
#include "sitcssinitialvalueprivate.h"
#include "sitcssnumbervalueprivate.h"
#include "sitcssshorthandpropertyprivate.h"
#include "sitcssstringvalueprivate.h"
#include "sitcssstylepropertyprivate.h"
#include "sitcsstransitionprivate.h"
#include "sitcssvaluesprivate.h"
#include "sitprivate.h"
#include "sitsettings.h"
#include "sitstyleanimationprivate.h"
#include "sitstylepropertyprivate.h"
#include "sitstyleproviderprivate.h"
#include "sitcssdimensionvalueprivate.h"


static void sit_css_static_style_compute_value (SitCssStaticStyle    *style,
                                                guint                 id,
                                                SitCssValue          *specified,
                                                SitCssSection        *section,
                                                SitCssComputeContext *context);

#define GET_VALUES(v) (SitCssValue **)((guint8*)(v) + sizeof (SitCssValues))

#define DEFINE_VALUES(ENUM, TYPE, NAME) \
void \
sit_css_## NAME ## _values_compute_changes_and_affects (SitCssStyle *style1, \
                                                        SitCssStyle *style2, \
                                                        SitBitmask    **changes, \
                                                        SitCssAffects *affects) \
{ \
  SitCssValue **g1 = GET_VALUES (style1->NAME); \
  SitCssValue **g2 = GET_VALUES (style2->NAME); \
  SitCssValue **u1 = GET_VALUES (style1->used); \
  SitCssValue **u2 = GET_VALUES (style2->used); \
  int i; \
  for (i = 0; i < G_N_ELEMENTS (NAME ## _props); i++) \
    { \
      guint id = NAME ## _props[i]; \
      int j = used_props_map[id]; \
      SitCssValue *v1 = j < 0 ? g1[i] : u1[j]; \
      SitCssValue *v2 = j < 0 ? g2[i] : u2[j]; \
      if (!sit_css_value_equal (v1, v2)) \
        { \
          *changes = _sit_bitmask_set (*changes, id, TRUE); \
          *affects |= _sit_css_style_property_get_affects (_sit_css_style_property_lookup_by_id (id)); \
        } \
    } \
} \
\
static inline void \
sit_css_ ## NAME ## _values_new_compute (SitCssStaticStyle    *sstyle, \
                                         SitCssLookup         *lookup, \
                                         SitCssComputeContext *context) \
{ \
  SitCssStyle *style = (SitCssStyle *)sstyle; \
  int i; \
\
  style->NAME = (SitCss ## TYPE ## Values *)sit_css_values_new (SIT_CSS_ ## ENUM ## _VALUES); \
\
  for (i = 0; i < G_N_ELEMENTS (NAME ## _props); i++) \
    { \
      guint id = NAME ## _props[i]; \
      sit_css_static_style_compute_value (sstyle, \
                                          id, \
                                          lookup->values[id].value, \
                                          lookup->values[id].section, \
                                          context); \
    } \
} \
static SitBitmask * sit_css_ ## NAME ## _values_mask; \
static SitCssValues * sit_css_ ## NAME ## _initial_values; \
\
static SitCssValues * sit_css_ ## NAME ## _create_initial_values (void); \
\
static void \
sit_css_ ## NAME ## _values_init (void) \
{ \
  int i; \
  sit_css_ ## NAME ## _values_mask = _sit_bitmask_new (); \
  for (i = 0; i < G_N_ELEMENTS(NAME ## _props); i++) \
    { \
      guint id = NAME ## _props[i]; \
      sit_css_ ## NAME ## _values_mask = _sit_bitmask_set (sit_css_ ## NAME ## _values_mask, id, TRUE); \
    } \
\
  sit_css_ ## NAME ## _initial_values = sit_css_ ## NAME ## _create_initial_values (); \
} \
\
static inline gboolean \
sit_css_ ## NAME ## _values_unset (const SitCssLookup *lookup) \
{ \
  const SitBitmask *set_values = _sit_css_lookup_get_set_values (lookup); \
  return !_sit_bitmask_intersects (set_values, sit_css_ ## NAME ## _values_mask); \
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

#define VERIFY_MASK(NAME) \
  { \
    SitBitmask *copy; \
    copy = _sit_bitmask_intersect (_sit_bitmask_copy (sit_css_ ## NAME ## _values_mask), all); \
    g_assert (_sit_bitmask_equals (copy, sit_css_ ## NAME ## _values_mask)); \
    _sit_bitmask_free (copy); \
  } \
 all = _sit_bitmask_subtract (all, sit_css_ ## NAME ## _values_mask);
  
/* Verify that every style property is present in one group, and none
 * is present in more than one group.
 */
static void
verify_style_groups (void)
{
  SitBitmask *all;
  guint id;

  all = _sit_bitmask_new ();

  for (id = 0; id < SIT_CSS_PROPERTY_N_PROPERTIES; id++)
    all = _sit_bitmask_set (all, id, TRUE);

  VERIFY_MASK (core);
  VERIFY_MASK (background);
  VERIFY_MASK (border);
  VERIFY_MASK (icon);
  VERIFY_MASK (outline);
  VERIFY_MASK (font);
  VERIFY_MASK (text_decoration);
  VERIFY_MASK (font_variant);
  VERIFY_MASK (animation);
  VERIFY_MASK (transition);
  VERIFY_MASK (size);
  VERIFY_MASK (other);

  g_assert (_sit_bitmask_is_empty (all));

  _sit_bitmask_free (all);
}

#undef VERIFY_MASK

static void
verify_used_map (void)
{
  for (guint id = 0; id < SIT_CSS_PROPERTY_N_PROPERTIES; id++)
    {
      if (used_props_map[id] != -1)
        g_assert (used_props[used_props_map[id]] == id);
    }

  for (guint i = 0; i < G_N_ELEMENTS (used_props); i++)
    {
      g_assert (used_props_map[used_props[i]] == i);
    }
}

G_DEFINE_TYPE (SitCssStaticStyle, sit_css_static_style, SIT_TYPE_CSS_STYLE)

static SitCssSection *
sit_css_static_style_get_section (SitCssStyle *style,
                                  guint        id)
{
  SitCssStaticStyle *sstyle = SIT_CSS_STATIC_STYLE (style);

  if (sstyle->sections == NULL ||
      id >= sstyle->sections->len)
    return NULL;

  return g_ptr_array_index (sstyle->sections, id);
}

static void
sit_css_static_style_dispose (GObject *object)
{
  SitCssStaticStyle *style = SIT_CSS_STATIC_STYLE (object);

  if (style->sections)
    {
      g_ptr_array_unref (style->sections);
      style->sections = NULL;
    }

  if (style->original_values)
    {
      g_ptr_array_unref (style->original_values);
      style->original_values = NULL;
    }

  G_OBJECT_CLASS (sit_css_static_style_parent_class)->dispose (object);
}

static SitCssStaticStyle *
sit_css_static_style_get_static_style (SitCssStyle *style)
{
  return (SitCssStaticStyle *)style;
}

static SitCssValue *
sit_css_static_style_get_original_value (SitCssStyle *style,
                                         guint        id)
{
  SitCssStaticStyle *sstyle = SIT_CSS_STATIC_STYLE (style);

  if (sstyle->original_values == NULL ||
      id >= sstyle->original_values->len)
    return NULL;

  return g_ptr_array_index (sstyle->original_values, id);
}

static void
sit_css_static_style_class_init (SitCssStaticStyleClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitCssStyleClass *style_class = SIT_CSS_STYLE_CLASS (klass);

  object_class->dispose = sit_css_static_style_dispose;

  style_class->get_section = sit_css_static_style_get_section;
  style_class->get_static_style = sit_css_static_style_get_static_style;
  style_class->get_original_value = sit_css_static_style_get_original_value;

  sit_css_core_values_init ();
  sit_css_background_values_init ();
  sit_css_border_values_init ();
  sit_css_icon_values_init ();
  sit_css_outline_values_init ();
  sit_css_font_values_init ();
  sit_css_text_decoration_values_init ();
  sit_css_font_variant_values_init ();
  sit_css_animation_values_init ();
  sit_css_transition_values_init ();
  sit_css_size_values_init ();
  sit_css_other_values_init ();

  verify_style_groups ();
  verify_used_map ();
}

static void
sit_css_static_style_init (SitCssStaticStyle *style)
{
}

static void
maybe_unref_section (gpointer section)
{
  if (section)
    sit_css_section_unref (section);
}

static void
maybe_unref_value (gpointer value)
{
  if (value)
    sit_css_value_unref (value);
}

static inline void
sit_css_take_value (SitCssValue **variable,
                    SitCssValue  *value)
{
  if (*variable)
    sit_css_value_unref (*variable);
  *variable = value;
}

static void
sit_css_static_style_set_value (SitCssStaticStyle *sstyle,
                                guint              id,
                                SitCssValue       *value,
                                SitCssValue       *original_value,
                                SitCssSection     *section)
{
  SitCssStyle *style = (SitCssStyle *)sstyle;

  switch (id)
    {
    case SIT_CSS_PROPERTY_COLOR:
      sit_css_take_value (&style->core->color, value);
      break;
    case SIT_CSS_PROPERTY_DPI:
      sit_css_take_value (&style->core->dpi, value);
      break;
    case SIT_CSS_PROPERTY_FONT_SIZE:
      sit_css_take_value (&style->core->font_size, value);
      break;
    case SIT_CSS_PROPERTY_ICON_PALETTE:
      sit_css_take_value (&style->core->icon_palette, value);
      break;
    case SIT_CSS_PROPERTY_BACKGROUND_COLOR:
      sit_css_take_value (&style->background->background_color, value);
      break;
    case SIT_CSS_PROPERTY_FONT_FAMILY:
      sit_css_take_value (&style->font->font_family, value);
      break;
    case SIT_CSS_PROPERTY_FONT_STYLE:
      sit_css_take_value (&style->font->font_style, value);
      break;
    case SIT_CSS_PROPERTY_FONT_WEIGHT:
      sit_css_take_value (&style->font->font_weight, value);
      break;
    case SIT_CSS_PROPERTY_FONT_STRETCH:
      sit_css_take_value (&style->font->font_stretch, value);
      break;
    case SIT_CSS_PROPERTY_LETTER_SPACING:
      sit_css_take_value (&style->font->letter_spacing, value);
      break;
    case SIT_CSS_PROPERTY_LINE_HEIGHT:
      sit_css_take_value (&style->font->line_height, value);
      break;
    case SIT_CSS_PROPERTY_TEXT_DECORATION_LINE:
      sit_css_take_value (&style->text_decoration->text_decoration_line, value);
      break;
    case SIT_CSS_PROPERTY_TEXT_DECORATION_COLOR:
      sit_css_take_value (&style->text_decoration->text_decoration_color, value);
      break;
    case SIT_CSS_PROPERTY_TEXT_DECORATION_STYLE:
      sit_css_take_value (&style->text_decoration->text_decoration_style, value);
      break;
    case SIT_CSS_PROPERTY_TEXT_TRANSFORM:
      sit_css_take_value (&style->font_variant->text_transform, value);
      break;
    case SIT_CSS_PROPERTY_FONT_KERNING:
      sit_css_take_value (&style->font_variant->font_kerning, value);
      break;
    case SIT_CSS_PROPERTY_FONT_VARIANT_LIGATURES:
      sit_css_take_value (&style->font_variant->font_variant_ligatures, value);
      break;
    case SIT_CSS_PROPERTY_FONT_VARIANT_POSITION:
      sit_css_take_value (&style->font_variant->font_variant_position, value);
      break;
    case SIT_CSS_PROPERTY_FONT_VARIANT_CAPS:
      sit_css_take_value (&style->font_variant->font_variant_caps, value);
      break;
    case SIT_CSS_PROPERTY_FONT_VARIANT_NUMERIC:
      sit_css_take_value (&style->font_variant->font_variant_numeric, value);
      break;
    case SIT_CSS_PROPERTY_FONT_VARIANT_ALTERNATES:
      sit_css_take_value (&style->font_variant->font_variant_alternates, value);
      break;
    case SIT_CSS_PROPERTY_FONT_VARIANT_EAST_ASIAN:
      sit_css_take_value (&style->font_variant->font_variant_east_asian, value);
      break;
    case SIT_CSS_PROPERTY_TEXT_SHADOW:
      sit_css_take_value (&style->font->text_shadow, value);
      break;
    case SIT_CSS_PROPERTY_BOX_SHADOW:
      sit_css_take_value (&style->background->box_shadow, value);
      break;
    case SIT_CSS_PROPERTY_MARGIN_TOP:
      sit_css_take_value (&style->size->margin_top, value);
      break;
    case SIT_CSS_PROPERTY_MARGIN_LEFT:
      sit_css_take_value (&style->size->margin_left, value);
      break;
    case SIT_CSS_PROPERTY_MARGIN_BOTTOM:
      sit_css_take_value (&style->size->margin_bottom, value);
      break;
    case SIT_CSS_PROPERTY_MARGIN_RIGHT:
      sit_css_take_value (&style->size->margin_right, value);
      break;
    case SIT_CSS_PROPERTY_PADDING_TOP:
      sit_css_take_value (&style->size->padding_top, value);
      break;
    case SIT_CSS_PROPERTY_PADDING_LEFT:
      sit_css_take_value (&style->size->padding_left, value);
      break;
    case SIT_CSS_PROPERTY_PADDING_BOTTOM:
      sit_css_take_value (&style->size->padding_bottom, value);
      break;
    case SIT_CSS_PROPERTY_PADDING_RIGHT:
      sit_css_take_value (&style->size->padding_right, value);
      break;
    case SIT_CSS_PROPERTY_BORDER_TOP_STYLE:
      sit_css_take_value (&style->border->border_top_style, value);
      break;
    case SIT_CSS_PROPERTY_BORDER_TOP_WIDTH:
      sit_css_take_value (&style->border->border_top_width, value);
      break;
    case SIT_CSS_PROPERTY_BORDER_LEFT_STYLE:
      sit_css_take_value (&style->border->border_left_style, value);
      break;
    case SIT_CSS_PROPERTY_BORDER_LEFT_WIDTH:
      sit_css_take_value (&style->border->border_left_width, value);
      break;
    case SIT_CSS_PROPERTY_BORDER_BOTTOM_STYLE:
      sit_css_take_value (&style->border->border_bottom_style, value);
      break;
    case SIT_CSS_PROPERTY_BORDER_BOTTOM_WIDTH:
      sit_css_take_value (&style->border->border_bottom_width, value);
      break;
    case SIT_CSS_PROPERTY_BORDER_RIGHT_STYLE:
      sit_css_take_value (&style->border->border_right_style, value);
      break;
    case SIT_CSS_PROPERTY_BORDER_RIGHT_WIDTH:
      sit_css_take_value (&style->border->border_right_width, value);
      break;
    case SIT_CSS_PROPERTY_BORDER_TOP_LEFT_RADIUS:
      sit_css_take_value (&style->border->border_top_left_radius, value);
      break;
    case SIT_CSS_PROPERTY_BORDER_TOP_RIGHT_RADIUS:
      sit_css_take_value (&style->border->border_top_right_radius, value);
      break;
    case SIT_CSS_PROPERTY_BORDER_BOTTOM_RIGHT_RADIUS:
      sit_css_take_value (&style->border->border_bottom_right_radius, value);
      break;
    case SIT_CSS_PROPERTY_BORDER_BOTTOM_LEFT_RADIUS:
      sit_css_take_value (&style->border->border_bottom_left_radius, value);
      break;
    case SIT_CSS_PROPERTY_OUTLINE_STYLE:
      sit_css_take_value (&style->outline->outline_style, value);
      break;
    case SIT_CSS_PROPERTY_OUTLINE_WIDTH:
      sit_css_take_value (&style->outline->outline_width, value);
      break;
    case SIT_CSS_PROPERTY_OUTLINE_OFFSET:
      sit_css_take_value (&style->outline->outline_offset, value);
      break;
    case SIT_CSS_PROPERTY_BACKGROUND_CLIP:
      sit_css_take_value (&style->background->background_clip, value);
      break;
    case SIT_CSS_PROPERTY_BACKGROUND_ORIGIN:
      sit_css_take_value (&style->background->background_origin, value);
      break;
    case SIT_CSS_PROPERTY_BACKGROUND_SIZE:
      sit_css_take_value (&style->background->background_size, value);
      break;
    case SIT_CSS_PROPERTY_BACKGROUND_POSITION:
      sit_css_take_value (&style->background->background_position, value);
      break;
    case SIT_CSS_PROPERTY_BORDER_TOP_COLOR:
      sit_css_take_value (&style->border->border_top_color, value);
      break;
    case SIT_CSS_PROPERTY_BORDER_RIGHT_COLOR:
      sit_css_take_value (&style->border->border_right_color, value);
      break;
    case SIT_CSS_PROPERTY_BORDER_BOTTOM_COLOR:
      sit_css_take_value (&style->border->border_bottom_color, value);
      break;
    case SIT_CSS_PROPERTY_BORDER_LEFT_COLOR:
      sit_css_take_value (&style->border->border_left_color, value);
      break;
    case SIT_CSS_PROPERTY_OUTLINE_COLOR:
      sit_css_take_value (&style->outline->outline_color, value);
      break;
    case SIT_CSS_PROPERTY_BACKGROUND_REPEAT:
      sit_css_take_value (&style->background->background_repeat, value);
      break;
    case SIT_CSS_PROPERTY_BACKGROUND_IMAGE:
      sit_css_take_value (&style->background->background_image, value);
      break;
    case SIT_CSS_PROPERTY_BACKGROUND_BLEND_MODE:
      sit_css_take_value (&style->background->background_blend_mode, value);
      break;
    case SIT_CSS_PROPERTY_BORDER_IMAGE_SOURCE:
      sit_css_take_value (&style->border->border_image_source, value);
      break;
    case SIT_CSS_PROPERTY_BORDER_IMAGE_REPEAT:
      sit_css_take_value (&style->border->border_image_repeat, value);
      break;
    case SIT_CSS_PROPERTY_BORDER_IMAGE_SLICE:
      sit_css_take_value (&style->border->border_image_slice, value);
      break;
    case SIT_CSS_PROPERTY_BORDER_IMAGE_WIDTH:
      sit_css_take_value (&style->border->border_image_width, value);
      break;
    case SIT_CSS_PROPERTY_ICON_SOURCE:
      sit_css_take_value (&style->other->icon_source, value);
      break;
    case SIT_CSS_PROPERTY_ICON_SIZE:
      sit_css_take_value (&style->icon->icon_size, value);
      break;
    case SIT_CSS_PROPERTY_ICON_SHADOW:
      sit_css_take_value (&style->icon->icon_shadow, value);
      break;
    case SIT_CSS_PROPERTY_ICON_STYLE:
      sit_css_take_value (&style->icon->icon_style, value);
      break;
    case SIT_CSS_PROPERTY_ICON_WEIGHT:
      sit_css_take_value (&style->icon->icon_weight, value);
      break;
    case SIT_CSS_PROPERTY_ICON_TRANSFORM:
      sit_css_take_value (&style->other->icon_transform, value);
      break;
    case SIT_CSS_PROPERTY_ICON_FILTER:
      sit_css_take_value (&style->other->icon_filter, value);
      break;
    case SIT_CSS_PROPERTY_BORDER_SPACING:
      sit_css_take_value (&style->size->border_spacing, value);
      break;
    case SIT_CSS_PROPERTY_TRANSFORM:
      sit_css_take_value (&style->other->transform, value);
      break;
    case SIT_CSS_PROPERTY_TRANSFORM_ORIGIN:
      sit_css_take_value (&style->other->transform_origin, value);
      break;
    case SIT_CSS_PROPERTY_MIN_WIDTH:
      sit_css_take_value (&style->size->min_width, value);
      break;
    case SIT_CSS_PROPERTY_MIN_HEIGHT:
      sit_css_take_value (&style->size->min_height, value);
      break;
    case SIT_CSS_PROPERTY_TRANSITION_PROPERTY:
      sit_css_take_value (&style->transition->transition_property, value);
      break;
    case SIT_CSS_PROPERTY_TRANSITION_DURATION:
      sit_css_take_value (&style->transition->transition_duration, value);
      break;
    case SIT_CSS_PROPERTY_TRANSITION_TIMING_FUNCTION:
      sit_css_take_value (&style->transition->transition_timing_function, value);
      break;
    case SIT_CSS_PROPERTY_TRANSITION_DELAY:
      sit_css_take_value (&style->transition->transition_delay, value);
      break;
    case SIT_CSS_PROPERTY_ANIMATION_NAME:
      sit_css_take_value (&style->animation->animation_name, value);
      break;
    case SIT_CSS_PROPERTY_ANIMATION_DURATION:
      sit_css_take_value (&style->animation->animation_duration, value);
      break;
    case SIT_CSS_PROPERTY_ANIMATION_TIMING_FUNCTION:
      sit_css_take_value (&style->animation->animation_timing_function, value);
      break;
    case SIT_CSS_PROPERTY_ANIMATION_ITERATION_COUNT:
      sit_css_take_value (&style->animation->animation_iteration_count, value);
      break;
    case SIT_CSS_PROPERTY_ANIMATION_DIRECTION:
      sit_css_take_value (&style->animation->animation_direction, value);
      break;
    case SIT_CSS_PROPERTY_ANIMATION_PLAY_STATE:
      sit_css_take_value (&style->animation->animation_play_state, value);
      break;
    case SIT_CSS_PROPERTY_ANIMATION_DELAY:
      sit_css_take_value (&style->animation->animation_delay, value);
      break;
    case SIT_CSS_PROPERTY_ANIMATION_FILL_MODE:
      sit_css_take_value (&style->animation->animation_fill_mode, value);
      break;
    case SIT_CSS_PROPERTY_OPACITY:
      sit_css_take_value (&style->other->opacity, value);
      break;
    case SIT_CSS_PROPERTY_BACKDROP_FILTER:
      sit_css_take_value (&style->other->backdrop_filter, value);
      break;
    case SIT_CSS_PROPERTY_FILTER:
      sit_css_take_value (&style->other->filter, value);
      break;
    case SIT_CSS_PROPERTY_CARET_COLOR:
      sit_css_take_value (&style->font->caret_color, value);
      break;
    case SIT_CSS_PROPERTY_SECONDARY_CARET_COLOR:
      sit_css_take_value (&style->font->secondary_caret_color, value);
      break;
    case SIT_CSS_PROPERTY_FONT_FEATURE_SETTINGS:
      sit_css_take_value (&style->font->font_feature_settings, value);
      break;
    case SIT_CSS_PROPERTY_FONT_VARIATION_SETTINGS:
      sit_css_take_value (&style->font->font_variation_settings, value);
      break;

    default:
      g_assert_not_reached ();
      break;
    }

  if (sstyle->sections && sstyle->sections->len > id && g_ptr_array_index (sstyle->sections, id))
    {
      sit_css_section_unref (g_ptr_array_index (sstyle->sections, id));
      g_ptr_array_index (sstyle->sections, id) = NULL;
    }

  if (section)
    {
      if (sstyle->sections == NULL)
        sstyle->sections = g_ptr_array_new_with_free_func (maybe_unref_section);
      if (sstyle->sections->len <= id)
        g_ptr_array_set_size (sstyle->sections, id + 1);
      g_ptr_array_index (sstyle->sections, id) = sit_css_section_ref (section);
    }

  if (sstyle->original_values && sstyle->original_values->len > id &&
      g_ptr_array_index (sstyle->original_values, id))
    {
      sit_css_value_unref (g_ptr_array_index (sstyle->original_values, id));
      g_ptr_array_index (sstyle->original_values, id) = NULL;
    }

  if (original_value)
    {
      if (sstyle->original_values == NULL)
        sstyle->original_values = g_ptr_array_new_with_free_func (maybe_unref_value);
      if (sstyle->original_values->len <= id)
        g_ptr_array_set_size (sstyle->original_values, id + 1);
      g_ptr_array_index (sstyle->original_values, id) = sit_css_value_ref (original_value);
    }
}

static SitCssStyle *default_style;

static void
clear_default_style (gpointer data)
{
  g_set_object (&default_style, NULL);
}

SitCssStyle *
sit_css_static_style_get_default (void)
{
  /* FIXME: This really depends on the screen, but we don't have
   * a screen at hand when we call this function, and in practice,
   * the default style is always replaced by something else
   * before we use it.
   */
  if (default_style == NULL)
    {
      SitCountingBloomFilter filter = SIT_COUNTING_BLOOM_FILTER_INIT;
      SitSettings *settings;

      settings = sit_settings_get_default ();
      default_style = sit_css_static_style_new_compute (SIT_STYLE_PROVIDER (settings),
                                                        &filter,
                                                        NULL,
                                                        0);
      g_object_set_data_full (G_OBJECT (settings), I_("gtk-default-style"),
                              default_style, clear_default_style);
    }

  return default_style;
}

static SitCssValues *
sit_css_core_create_initial_values (void)
{
  return NULL;
}

static SitCssValues *
sit_css_background_create_initial_values (void)
{
  SitCssBackgroundValues *values;
  SitCssComputeContext context = { NULL, };

  values = (SitCssBackgroundValues *)sit_css_values_new (SIT_CSS_BACKGROUND_INITIAL_VALUES);

  values->background_color = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_BACKGROUND_COLOR, &context);
  values->box_shadow = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_BOX_SHADOW, &context);
  values->background_clip = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_BACKGROUND_CLIP, &context);
  values->background_origin = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_BACKGROUND_ORIGIN, &context);
  values->background_size = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_BACKGROUND_SIZE, &context);
  values->background_position = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_BACKGROUND_POSITION, &context);
  values->background_repeat = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_BACKGROUND_REPEAT, &context);
  values->background_image = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_BACKGROUND_IMAGE, &context);
  values->background_blend_mode = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_BACKGROUND_BLEND_MODE, &context);

  return (SitCssValues *)values;
}

static SitCssValues *
sit_css_border_create_initial_values (void)
{
  SitCssBorderValues *values;
  SitCssComputeContext context = { NULL, };

  values = (SitCssBorderValues *)sit_css_values_new (SIT_CSS_BORDER_INITIAL_VALUES);

  values->border_top_style = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_BORDER_TOP_STYLE, &context);
  values->border_top_width = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_BORDER_TOP_WIDTH, &context);
  values->border_left_style = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_BORDER_LEFT_STYLE, &context);
  values->border_left_width = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_BORDER_LEFT_WIDTH, &context);
  values->border_bottom_style = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_BORDER_BOTTOM_STYLE, &context);
  values->border_bottom_width = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_BORDER_BOTTOM_WIDTH, &context);
  values->border_right_style = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_BORDER_RIGHT_STYLE, &context);
  values->border_right_width = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_BORDER_RIGHT_WIDTH, &context);
  values->border_top_left_radius = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_BORDER_TOP_LEFT_RADIUS, &context);
  values->border_top_right_radius = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_BORDER_TOP_RIGHT_RADIUS, &context);
  values->border_bottom_left_radius = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_BORDER_BOTTOM_LEFT_RADIUS, &context);
  values->border_bottom_right_radius = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_BORDER_BOTTOM_RIGHT_RADIUS, &context);
  values->border_top_color = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_BORDER_TOP_COLOR, &context);
  values->border_right_color = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_BORDER_RIGHT_COLOR, &context);
  values->border_bottom_color = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_BORDER_BOTTOM_COLOR, &context);
  values->border_left_color = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_BORDER_LEFT_COLOR, &context);
  values->border_image_source = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_BORDER_IMAGE_SOURCE, &context);
  values->border_image_repeat = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_BORDER_IMAGE_REPEAT, &context);
  values->border_image_slice = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_BORDER_IMAGE_SLICE, &context);
  values->border_image_width = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_BORDER_IMAGE_WIDTH, &context);

  return (SitCssValues *)values;
}

static SitCssValues *
sit_css_outline_create_initial_values (void)
{
  SitCssOutlineValues *values;
  SitCssComputeContext context = { NULL, };

  values = (SitCssOutlineValues *)sit_css_values_new (SIT_CSS_OUTLINE_INITIAL_VALUES);

  values->outline_style = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_OUTLINE_STYLE, &context);
  values->outline_width = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_OUTLINE_WIDTH, &context);
  values->outline_offset = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_OUTLINE_OFFSET, &context);
  values->outline_color = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_OUTLINE_COLOR, &context);

  return (SitCssValues *)values;
}

static SitCssValues *
sit_css_icon_create_initial_values (void)
{
  return NULL;
}

static SitCssValues *
sit_css_font_create_initial_values (void)
{
  return NULL;
}

static SitCssValues *
sit_css_text_decoration_create_initial_values (void)
{
  SitCssTextDecorationValues *values;
  SitCssComputeContext context = { NULL, };

  values = (SitCssTextDecorationValues *)sit_css_values_new (SIT_CSS_TEXT_DECORATION_INITIAL_VALUES);

  values->text_decoration_line = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_TEXT_DECORATION_LINE, &context);
  values->text_decoration_color = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_TEXT_DECORATION_COLOR, &context);
  values->text_decoration_style = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_TEXT_DECORATION_STYLE, &context);

  return (SitCssValues *)values;
}

static SitCssValues *
sit_css_font_variant_create_initial_values (void)
{
  return NULL;
}

static SitCssValues *
sit_css_animation_create_initial_values (void)
{
  SitCssAnimationValues *values;
  SitCssComputeContext context = { NULL, };

  values = (SitCssAnimationValues *)sit_css_values_new (SIT_CSS_ANIMATION_INITIAL_VALUES);

  values->animation_name = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_ANIMATION_NAME, &context);
  values->animation_duration = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_ANIMATION_DURATION, &context);
  values->animation_timing_function = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_ANIMATION_TIMING_FUNCTION, &context);
  values->animation_iteration_count = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_ANIMATION_ITERATION_COUNT, &context);
  values->animation_direction = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_ANIMATION_DIRECTION, &context);
  values->animation_play_state = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_ANIMATION_PLAY_STATE, &context);
  values->animation_delay = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_ANIMATION_DELAY, &context);
  values->animation_fill_mode = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_ANIMATION_FILL_MODE, &context);

  return (SitCssValues *)values;
}

static SitCssValues *
sit_css_transition_create_initial_values (void)
{
  SitCssTransitionValues *values;
  SitCssComputeContext context = { NULL, };

  values = (SitCssTransitionValues *)sit_css_values_new (SIT_CSS_TRANSITION_INITIAL_VALUES);

  values->transition_property = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_TRANSITION_PROPERTY, &context);
  values->transition_duration = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_TRANSITION_DURATION, &context);
  values->transition_timing_function = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_TRANSITION_TIMING_FUNCTION, &context);
  values->transition_delay = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_TRANSITION_DELAY, &context);

  return (SitCssValues *)values;
}

static SitCssValues *
sit_css_size_create_initial_values (void)
{
  SitCssSizeValues *values;
  SitCssComputeContext context = { NULL, };

  values = (SitCssSizeValues *)sit_css_values_new (SIT_CSS_SIZE_INITIAL_VALUES);

  values->margin_top = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_MARGIN_TOP, &context);
  values->margin_left = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_MARGIN_LEFT, &context);
  values->margin_bottom = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_MARGIN_BOTTOM, &context);
  values->margin_right = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_MARGIN_RIGHT, &context);
  values->padding_top = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_PADDING_TOP, &context);
  values->padding_left = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_PADDING_LEFT, &context);
  values->padding_bottom = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_PADDING_BOTTOM, &context);
  values->padding_right = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_PADDING_RIGHT, &context);
  values->border_spacing = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_BORDER_SPACING, &context);
  values->min_width = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_MIN_WIDTH, &context);
  values->min_height = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_MIN_HEIGHT, &context);

  return (SitCssValues *)values;
}

static SitCssValues *
sit_css_other_create_initial_values (void)
{
  SitCssOtherValues *values;
  SitCssComputeContext context = { NULL, };

  values = (SitCssOtherValues *)sit_css_values_new (SIT_CSS_OTHER_INITIAL_VALUES);

  values->icon_source = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_ICON_SOURCE, &context);
  values->icon_transform = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_ICON_TRANSFORM, &context);
  values->icon_filter = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_ICON_FILTER, &context);
  values->transform = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_TRANSFORM, &context);
  values->transform_origin = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_TRANSFORM_ORIGIN, &context);
  values->opacity = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_OPACITY, &context);
  values->backdrop_filter = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_BACKDROP_FILTER, &context);
  values->filter = _sit_css_initial_value_new_compute (SIT_CSS_PROPERTY_FILTER, &context);

  return (SitCssValues *)values;
}

static void
sit_css_lookup_resolve (SitCssLookup      *lookup,
                        SitStyleProvider  *provider,
                        SitCssStaticStyle *sstyle,
                        SitCssStyle       *parent_style)
{
  SitCssStyle *style = (SitCssStyle *)sstyle;
  SitCssValue *shorthands[SIT_CSS_SHORTHAND_PROPERTY_N_PROPERTIES] = { NULL, };
  SitCssComputeContext context = { NULL, };

  sit_internal_return_if_fail (lookup != NULL);
  sit_internal_return_if_fail (SIT_IS_STYLE_PROVIDER (provider));
  sit_internal_return_if_fail (SIT_IS_CSS_STATIC_STYLE (style));
  sit_internal_return_if_fail (parent_style == NULL || SIT_IS_CSS_STYLE (parent_style));

  if (lookup->custom_values)
    {
      GHashTableIter iter;
      gpointer id;
      SitCssVariableValue *value;

      g_clear_pointer (&style->variables, sit_css_variable_set_unref);
      style->variables = sit_css_variable_set_new ();

      g_hash_table_iter_init (&iter, lookup->custom_values);

      while (g_hash_table_iter_next (&iter, &id, (gpointer) &value))
        sit_css_variable_set_add (style->variables, GPOINTER_TO_INT (id), value);

      sit_css_variable_set_resolve_cycles (style->variables);

      if (parent_style)
        {
          sit_css_variable_set_set_parent (style->variables,
                                           parent_style->variables);
        }
    }
  else if (parent_style && parent_style->variables)
    {
      g_clear_pointer (&style->variables, sit_css_variable_set_unref);
      style->variables = sit_css_variable_set_ref (parent_style->variables);
    }

  context.provider = provider;
  context.style = (SitCssStyle *) sstyle;
  context.parent_style = parent_style;
  context.variables = NULL;
  context.shorthands = shorthands;

  if (_sit_bitmask_is_empty (_sit_css_lookup_get_set_values (lookup)))
    {
      style->background = (SitCssBackgroundValues *)sit_css_values_ref (sit_css_background_initial_values);
      style->border = (SitCssBorderValues *)sit_css_values_ref (sit_css_border_initial_values);
      style->outline = (SitCssOutlineValues *)sit_css_values_ref (sit_css_outline_initial_values);
      style->text_decoration = (SitCssTextDecorationValues *)sit_css_values_ref (sit_css_text_decoration_initial_values);
      style->animation = (SitCssAnimationValues *)sit_css_values_ref (sit_css_animation_initial_values);
      style->transition = (SitCssTransitionValues *)sit_css_values_ref (sit_css_transition_initial_values);
      style->size = (SitCssSizeValues *)sit_css_values_ref (sit_css_size_initial_values);
      style->other = (SitCssOtherValues *)sit_css_values_ref (sit_css_other_initial_values);

      if (parent_style)
        {
          style->core = (SitCssCoreValues *)sit_css_values_ref ((SitCssValues *)parent_style->core);
          style->icon = (SitCssIconValues *)sit_css_values_ref ((SitCssValues *)parent_style->icon);
          style->font = (SitCssFontValues *)sit_css_values_ref ((SitCssValues *)parent_style->font);
          style->font_variant = (SitCssFontVariantValues *)sit_css_values_ref ((SitCssValues *)parent_style->font_variant);
        }
      else
        {
          sit_css_core_values_new_compute (sstyle, lookup, &context);
          sit_css_icon_values_new_compute (sstyle, lookup, &context);
          sit_css_font_values_new_compute (sstyle, lookup, &context);
          sit_css_font_variant_values_new_compute (sstyle, lookup, &context);
        }

      goto resolve;
    }

  if (parent_style && sit_css_core_values_unset (lookup))
    style->core = (SitCssCoreValues *)sit_css_values_ref ((SitCssValues *)parent_style->core);
  else
    sit_css_core_values_new_compute (sstyle, lookup, &context);

  if (sit_css_background_values_unset (lookup))
    style->background = (SitCssBackgroundValues *)sit_css_values_ref (sit_css_background_initial_values);
  else
    sit_css_background_values_new_compute (sstyle, lookup, &context);

  if (sit_css_border_values_unset (lookup))
    style->border = (SitCssBorderValues *)sit_css_values_ref (sit_css_border_initial_values);
  else
    sit_css_border_values_new_compute (sstyle, lookup, &context);

  if (parent_style && sit_css_icon_values_unset (lookup))
    style->icon = (SitCssIconValues *)sit_css_values_ref ((SitCssValues *)parent_style->icon);
  else
    sit_css_icon_values_new_compute (sstyle, lookup, &context);

  if (sit_css_outline_values_unset (lookup))
    style->outline = (SitCssOutlineValues *)sit_css_values_ref (sit_css_outline_initial_values);
  else
    sit_css_outline_values_new_compute (sstyle, lookup, &context);

  if (parent_style && sit_css_font_values_unset (lookup))
    style->font = (SitCssFontValues *)sit_css_values_ref ((SitCssValues *)parent_style->font);
  else
    sit_css_font_values_new_compute (sstyle, lookup, &context);

  if (sit_css_text_decoration_values_unset (lookup))
    style->text_decoration = (SitCssTextDecorationValues *)sit_css_values_ref (sit_css_text_decoration_initial_values);
  else
    sit_css_text_decoration_values_new_compute (sstyle, lookup, &context);

  if (parent_style && sit_css_font_variant_values_unset (lookup))
    style->font_variant = (SitCssFontVariantValues *)sit_css_values_ref ((SitCssValues *)parent_style->font_variant);
  else
    sit_css_font_variant_values_new_compute (sstyle, lookup, &context);

  if (sit_css_animation_values_unset (lookup))
    style->animation = (SitCssAnimationValues *)sit_css_values_ref (sit_css_animation_initial_values);
  else
    sit_css_animation_values_new_compute (sstyle, lookup, &context);

  if (sit_css_transition_values_unset (lookup))
    style->transition = (SitCssTransitionValues *)sit_css_values_ref (sit_css_transition_initial_values);
  else
    sit_css_transition_values_new_compute (sstyle, lookup, &context);

  if (sit_css_size_values_unset (lookup))
    style->size = (SitCssSizeValues *)sit_css_values_ref (sit_css_size_initial_values);
  else
    sit_css_size_values_new_compute (sstyle, lookup, &context);

  if (sit_css_other_values_unset (lookup))
    style->other = (SitCssOtherValues *)sit_css_values_ref (sit_css_other_initial_values);
  else
    sit_css_other_values_new_compute (sstyle, lookup, &context);

resolve:
  sit_css_style_resolve_used_values (style, &context);

  for (unsigned int i = 0; i < SIT_CSS_SHORTHAND_PROPERTY_N_PROPERTIES; i++)
    {
      if (shorthands[i])
        sit_css_value_unref (shorthands[i]);
    }
}

SitCssStyle *
sit_css_static_style_new_compute (SitStyleProvider             *provider,
                                  const SitCountingBloomFilter *filter,
                                  SitCssNode                   *node,
                                  SitCssChange                  change)
{
  SitCssStaticStyle *result;
  SitCssLookup lookup;
  SitCssNode *parent;

  _sit_css_lookup_init (&lookup);

  if (node)
    sit_style_provider_lookup (provider,
                               filter,
                               node,
                               &lookup,
                               change == 0 ? &change : NULL);

  result = g_object_new (SIT_TYPE_CSS_STATIC_STYLE, NULL);

  result->change = change;

  if (node)
    parent = sit_css_node_get_parent (node);
  else
    parent = NULL;

  sit_css_lookup_resolve (&lookup,
                          provider,
                          result,
                          parent ? sit_css_node_get_style (parent) : NULL);

  _sit_css_lookup_destroy (&lookup);

  return SIT_CSS_STYLE (result);
}

G_STATIC_ASSERT (SIT_CSS_PROPERTY_BORDER_TOP_STYLE == SIT_CSS_PROPERTY_BORDER_TOP_WIDTH - 1);
G_STATIC_ASSERT (SIT_CSS_PROPERTY_BORDER_RIGHT_STYLE == SIT_CSS_PROPERTY_BORDER_RIGHT_WIDTH - 1);
G_STATIC_ASSERT (SIT_CSS_PROPERTY_BORDER_BOTTOM_STYLE == SIT_CSS_PROPERTY_BORDER_BOTTOM_WIDTH - 1);
G_STATIC_ASSERT (SIT_CSS_PROPERTY_BORDER_LEFT_STYLE == SIT_CSS_PROPERTY_BORDER_LEFT_WIDTH - 1);
G_STATIC_ASSERT (SIT_CSS_PROPERTY_OUTLINE_STYLE == SIT_CSS_PROPERTY_OUTLINE_WIDTH - 1);

static void
sit_css_static_style_compute_value (SitCssStaticStyle    *style,
                                    guint                 id,
                                    SitCssValue          *specified,
                                    SitCssSection        *section,
                                    SitCssComputeContext *context)
{
  SitCssValue *value, *original_value;
  SitBorderStyle border_style;

  sit_internal_return_if_fail (id < SIT_CSS_PROPERTY_N_PROPERTIES);

  /* special case according to http://dev.w3.org/csswg/css-backgrounds/#the-border-width */
  switch (id)
    {
      /* We have them ordered in sitcssstylepropertyimpl.c accordingly, so the
       * border styles are already computed when we compute the border widths.
       *
       * Note that we rely on ..._STYLE == ..._WIDTH - 1 here.
       */
      case SIT_CSS_PROPERTY_BORDER_TOP_WIDTH:
      case SIT_CSS_PROPERTY_BORDER_RIGHT_WIDTH:
      case SIT_CSS_PROPERTY_BORDER_BOTTOM_WIDTH:
      case SIT_CSS_PROPERTY_BORDER_LEFT_WIDTH:
      case SIT_CSS_PROPERTY_OUTLINE_WIDTH:
        border_style = _sit_css_border_style_value_get (sit_css_style_get_value ((SitCssStyle *)style, id - 1));
        if (border_style == SIT_BORDER_STYLE_NONE || border_style == SIT_BORDER_STYLE_HIDDEN)
          {
            sit_css_static_style_set_value (style, id, sit_css_dimension_value_new (0, SIT_CSS_NUMBER), NULL, section);
            return;
          }
        break;

      default:
        /* Go ahead */
        break;
    }

  /* http://www.w3.org/TR/css3-cascade/#cascade
   * Then, for every element, the value for each property can be found
   * by following this pseudo-algorithm:
   * 1) Identify all declarations that apply to the element
   */
  if (specified)
    {
      value = sit_css_value_compute (specified, id, context);

      if (sit_css_value_contains_variables (specified))
        original_value = specified;
      else
        original_value = NULL;
    }
  else if (context->parent_style && _sit_css_style_property_is_inherit (_sit_css_style_property_lookup_by_id (id)))
    {
      SitCssValue *parent_original_value;

      /* Just take the style from the parent */
      value = sit_css_value_ref (sit_css_style_get_computed_value (context->parent_style, id));

      parent_original_value = sit_css_style_get_original_value (context->parent_style, id);

      if (parent_original_value)
        original_value = parent_original_value;
      else
        original_value = NULL;
    }
  else
    {
      value = _sit_css_initial_value_new_compute (id, context);
      original_value = NULL;
    }

  sit_css_static_style_set_value (style, id, value, original_value, section);
}

SitCssChange
sit_css_static_style_get_change (SitCssStaticStyle *style)
{
  g_return_val_if_fail (SIT_IS_CSS_STATIC_STYLE (style), SIT_CSS_CHANGE_ANY);

  return style->change;
}

void
sit_css_custom_values_compute_changes_and_affects (SitCssStyle    *style1,
                                                   SitCssStyle    *style2,
                                                   SitBitmask    **changes,
                                                   SitCssAffects  *affects)
{
  if (sit_css_variable_set_equal (style1->variables, style2->variables))
    return;

  *changes = _sit_bitmask_set (*changes, SIT_CSS_PROPERTY_CUSTOM, TRUE);
}
