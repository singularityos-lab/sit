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

#pragma once

#include <glib-object.h>
#include <sit/css/sitcss.h>

#include "sit/render/sitbitmaskprivate.h"
#include "sit/sitcssvalueprivate.h"
#include "sit/sitcssvariablesetprivate.h"
#include "sit/css/sitcssvariablevalueprivate.h"

G_BEGIN_DECLS

#define SIT_TYPE_CSS_STYLE           (sit_css_style_get_type ())
#define SIT_CSS_STYLE(obj)           (G_TYPE_CHECK_INSTANCE_CAST (obj, SIT_TYPE_CSS_STYLE, SitCssStyle))
#define SIT_CSS_STYLE_CLASS(cls)     (G_TYPE_CHECK_CLASS_CAST (cls, SIT_TYPE_CSS_STYLE, SitCssStyleClass))
#define SIT_IS_CSS_STYLE(obj)        (G_TYPE_CHECK_INSTANCE_TYPE (obj, SIT_TYPE_CSS_STYLE))
#define SIT_IS_CSS_STYLE_CLASS(obj)  (G_TYPE_CHECK_CLASS_TYPE (obj, SIT_TYPE_CSS_STYLE))
#define SIT_CSS_STYLE_GET_CLASS(obj) (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_CSS_STYLE, SitCssStyleClass))

typedef enum {
  SIT_CSS_CORE_VALUES,
  SIT_CSS_CORE_INITIAL_VALUES,
  SIT_CSS_BACKGROUND_VALUES,
  SIT_CSS_BACKGROUND_INITIAL_VALUES,
  SIT_CSS_BORDER_VALUES,
  SIT_CSS_BORDER_INITIAL_VALUES,
  SIT_CSS_ICON_VALUES,
  SIT_CSS_ICON_INITIAL_VALUES,
  SIT_CSS_OUTLINE_VALUES,
  SIT_CSS_OUTLINE_INITIAL_VALUES,
  SIT_CSS_FONT_VALUES,
  SIT_CSS_FONT_INITIAL_VALUES,
  SIT_CSS_TEXT_DECORATION_VALUES,
  SIT_CSS_TEXT_DECORATION_INITIAL_VALUES,
  SIT_CSS_FONT_VARIANT_VALUES,
  SIT_CSS_FONT_VARIANT_INITIAL_VALUES,
  SIT_CSS_ANIMATION_VALUES,
  SIT_CSS_ANIMATION_INITIAL_VALUES,
  SIT_CSS_TRANSITION_VALUES,
  SIT_CSS_TRANSITION_INITIAL_VALUES,
  SIT_CSS_SIZE_VALUES,
  SIT_CSS_SIZE_INITIAL_VALUES,
  SIT_CSS_OTHER_VALUES,
  SIT_CSS_OTHER_INITIAL_VALUES,
  SIT_CSS_USED_VALUES,
} SitCssValuesType;

typedef struct _SitCssValues SitCssValues;
typedef struct _SitCssCoreValues SitCssCoreValues;
typedef struct _SitCssBackgroundValues SitCssBackgroundValues;
typedef struct _SitCssBorderValues SitCssBorderValues;
typedef struct _SitCssIconValues SitCssIconValues;
typedef struct _SitCssOutlineValues SitCssOutlineValues;
typedef struct _SitCssFontValues SitCssFontValues;
typedef struct _SitCssTextDecorationValues SitCssTextDecorationValues;
typedef struct _SitCssFontVariantValues SitCssFontVariantValues;
typedef struct _SitCssAnimationValues SitCssAnimationValues;
typedef struct _SitCssTransitionValues SitCssTransitionValues;
typedef struct _SitCssSizeValues SitCssSizeValues;
typedef struct _SitCssOtherValues SitCssOtherValues;
typedef struct _SitCssUsedValues SitCssUsedValues;

struct _SitCssValues {
  int ref_count;
  SitCssValuesType type;
};

struct _SitCssCoreValues {
  SitCssValues base;

  SitCssValue *color;
  SitCssValue *dpi;
  SitCssValue *font_size;
  SitCssValue *icon_palette;
};

struct _SitCssBackgroundValues {
  SitCssValues base;

  SitCssValue *background_color;
  SitCssValue *box_shadow;
  SitCssValue *background_clip;
  SitCssValue *background_origin;
  SitCssValue *background_size;
  SitCssValue *background_position;
  SitCssValue *background_repeat;
  SitCssValue *background_image;
  SitCssValue *background_blend_mode;
};

struct _SitCssBorderValues {
  SitCssValues base;

  SitCssValue *border_top_style;
  SitCssValue *border_top_width;
  SitCssValue *border_left_style;
  SitCssValue *border_left_width;
  SitCssValue *border_bottom_style;
  SitCssValue *border_bottom_width;
  SitCssValue *border_right_style;
  SitCssValue *border_right_width;
  SitCssValue *border_top_left_radius;
  SitCssValue *border_top_right_radius;
  SitCssValue *border_bottom_right_radius;
  SitCssValue *border_bottom_left_radius;
  SitCssValue *border_top_color;
  SitCssValue *border_right_color;
  SitCssValue *border_bottom_color;
  SitCssValue *border_left_color;
  SitCssValue *border_image_source;
  SitCssValue *border_image_repeat;
  SitCssValue *border_image_slice;
  SitCssValue *border_image_width;
};

struct _SitCssIconValues {
  SitCssValues base;

  SitCssValue *icon_size;
  SitCssValue *icon_shadow;
  SitCssValue *icon_style;
  SitCssValue *icon_weight;
};


struct _SitCssOutlineValues {
  SitCssValues base;

  SitCssValue *outline_style;
  SitCssValue *outline_width;
  SitCssValue *outline_offset;
  SitCssValue *outline_color;
};

struct _SitCssFontValues {
  SitCssValues base;

  SitCssValue *font_family;
  SitCssValue *font_style;
  SitCssValue *font_weight;
  SitCssValue *font_stretch;
  SitCssValue *letter_spacing;
  SitCssValue *text_shadow;
  SitCssValue *caret_color;
  SitCssValue *secondary_caret_color;
  SitCssValue *font_feature_settings;
  SitCssValue *font_variation_settings;
  SitCssValue *line_height;
};

struct _SitCssTextDecorationValues {
  SitCssValues base;

  SitCssValue *text_decoration_line;
  SitCssValue *text_decoration_color;
  SitCssValue *text_decoration_style;
};

struct _SitCssFontVariantValues {
  SitCssValues base;

  SitCssValue *text_transform;
  SitCssValue *font_kerning;
  SitCssValue *font_variant_ligatures;
  SitCssValue *font_variant_position;
  SitCssValue *font_variant_caps;
  SitCssValue *font_variant_numeric;
  SitCssValue *font_variant_alternates;
  SitCssValue *font_variant_east_asian;
};

struct _SitCssAnimationValues {
  SitCssValues base;

  SitCssValue *animation_name;
  SitCssValue *animation_duration;
  SitCssValue *animation_timing_function;
  SitCssValue *animation_iteration_count;
  SitCssValue *animation_direction;
  SitCssValue *animation_play_state;
  SitCssValue *animation_delay;
  SitCssValue *animation_fill_mode;
};

struct _SitCssTransitionValues {
  SitCssValues base;

  SitCssValue *transition_property;
  SitCssValue *transition_duration;
  SitCssValue *transition_timing_function;
  SitCssValue *transition_delay;
};

struct _SitCssSizeValues {
  SitCssValues base;

  SitCssValue *margin_top;
  SitCssValue *margin_left;
  SitCssValue *margin_bottom;
  SitCssValue *margin_right;
  SitCssValue *padding_top;
  SitCssValue *padding_left;
  SitCssValue *padding_bottom;
  SitCssValue *padding_right;
  SitCssValue *border_spacing;
  SitCssValue *min_width;
  SitCssValue *min_height;
};

struct _SitCssOtherValues {
  SitCssValues base;

  SitCssValue *icon_source;
  SitCssValue *icon_transform;
  SitCssValue *icon_filter;
  SitCssValue *transform;
  SitCssValue *transform_origin;
  SitCssValue *opacity;
  SitCssValue *backdrop_filter;
  SitCssValue *filter;
};

struct _SitCssUsedValues {
  SitCssValues base;

  SitCssValue *color;
  SitCssValue *icon_palette;
  SitCssValue *background_color;
  SitCssValue *box_shadow;
  SitCssValue *background_image;
  SitCssValue *border_top_color;
  SitCssValue *border_right_color;
  SitCssValue *border_bottom_color;
  SitCssValue *border_left_color;
  SitCssValue *border_image_source;
  SitCssValue *icon_shadow;
  SitCssValue *outline_color;
  SitCssValue *caret_color;
  SitCssValue *secondary_caret_color;
  SitCssValue *text_shadow;
  SitCssValue *text_decoration_color;
  SitCssValue *icon_source;
};

/* typedef struct _SitCssStyle           SitCssStyle; */
typedef struct _SitCssStyleClass      SitCssStyleClass;

struct _SitCssStyle
{
  GObject parent;

  SitCssCoreValues           *core;
  SitCssBackgroundValues     *background;
  SitCssBorderValues         *border;
  SitCssIconValues           *icon;
  SitCssOutlineValues        *outline;
  SitCssFontValues           *font;
  SitCssTextDecorationValues *text_decoration;
  SitCssFontVariantValues    *font_variant;
  SitCssAnimationValues      *animation;
  SitCssTransitionValues     *transition;
  SitCssSizeValues           *size;
  SitCssOtherValues          *other;
  SitCssUsedValues           *used;

  SitCssVariableSet          *variables;

  SitCssValue                *variable_values;
  int                         n_variable_values;
};

struct _SitCssStyleClass
{
  GObjectClass parent_class;

  /* Get the section the value at the given id was declared at or NULL if unavailable.
   * Optional: default impl will just return NULL */
  SitCssSection *       (* get_section)                         (SitCssStyle            *style,
                                                                 guint                   id);
  /* TRUE if this style will require changes based on timestamp */
  gboolean              (* is_static)                           (SitCssStyle            *style);

  SitCssStaticStyle *   (* get_static_style)                    (SitCssStyle            *style);

  SitCssValue *         (* get_original_value)                  (SitCssStyle            *style,
                                                                 guint                   id);
};

GType                   sit_css_style_get_type                  (void) G_GNUC_CONST;

SitCssValue *           sit_css_style_get_value                 (SitCssStyle            *style,
                                                                 guint                   id) G_GNUC_PURE;
SitCssValue *           sit_css_style_get_computed_value        (SitCssStyle            *style,
                                                                 guint                   id) G_GNUC_PURE;
SitCssValue *           sit_css_style_get_used_value            (SitCssStyle            *style,
                                                                 guint                   id) G_GNUC_PURE;
SitCssSection *         sit_css_style_get_section               (SitCssStyle            *style,
                                                                 guint                   id) G_GNUC_PURE;
gboolean                sit_css_style_is_static                 (SitCssStyle            *style) G_GNUC_PURE;
SitCssStaticStyle *     sit_css_style_get_static_style          (SitCssStyle            *style);

SitCssValue *           sit_css_style_get_original_value        (SitCssStyle            *style,
                                                                 guint                   id) G_GNUC_PURE;

char *                  sit_css_style_to_string                 (SitCssStyle            *style);
gboolean                sit_css_style_print                     (SitCssStyle            *style,
                                                                 GString                *string,
                                                                 guint                   indent,
                                                                 gboolean                skip_initial);

PangoTextTransform      sit_css_style_get_pango_text_transform  (SitCssStyle            *style);
char *                  sit_css_style_compute_font_features     (SitCssStyle            *style);
PangoAttrList *         sit_css_style_get_pango_attributes      (SitCssStyle            *style);
PangoFontDescription *  sit_css_style_get_pango_font            (SitCssStyle            *style);

void                    sit_css_style_lookup_symbolic_colors    (SitCssStyle            *style,
                                                                 SitRGBA                 color_out[5]);

SitCssVariableValue *   sit_css_style_get_custom_property       (SitCssStyle            *style,
                                                                 int                     id);
GArray *                sit_css_style_list_custom_properties    (SitCssStyle            *style);

SitCssValue *           sit_css_style_resolve_used_value        (SitCssStyle            *style,
                                                                 SitCssValue            *value,
                                                                 guint                   property_id,
                                                                 SitCssComputeContext   *context);
void                    sit_css_style_resolve_used_values       (SitCssStyle            *style,
                                                                 SitCssComputeContext   *context);

SitCssValues *sit_css_values_new   (SitCssValuesType  type);
SitCssValues *sit_css_values_ref   (SitCssValues     *values);
void          sit_css_values_unref (SitCssValues     *values);
SitCssValues *sit_css_values_copy  (SitCssValues     *values);

void sit_css_core_values_compute_changes_and_affects (SitCssStyle *style1,
                                                      SitCssStyle *style2,
                                                      SitBitmask    **changes,
                                                      SitCssAffects *affects);
void sit_css_background_values_compute_changes_and_affects (SitCssStyle *style1,
                                                      SitCssStyle *style2,
                                                      SitBitmask    **changes,
                                                      SitCssAffects *affects);
void sit_css_border_values_compute_changes_and_affects (SitCssStyle *style1,
                                                      SitCssStyle *style2,
                                                      SitBitmask    **changes,
                                                      SitCssAffects *affects);
void sit_css_icon_values_compute_changes_and_affects (SitCssStyle *style1,
                                                      SitCssStyle *style2,
                                                      SitBitmask    **changes,
                                                      SitCssAffects *affects);
void sit_css_outline_values_compute_changes_and_affects (SitCssStyle *style1,
                                                      SitCssStyle *style2,
                                                      SitBitmask    **changes,
                                                      SitCssAffects *affects);
void sit_css_font_values_compute_changes_and_affects (SitCssStyle *style1,
                                                      SitCssStyle *style2,
                                                      SitBitmask    **changes,
                                                      SitCssAffects *affects);
void sit_css_text_decoration_values_compute_changes_and_affects (SitCssStyle *style1,
                                                      SitCssStyle *style2,
                                                      SitBitmask    **changes,
                                                      SitCssAffects *affects);
void sit_css_font_variant_values_compute_changes_and_affects (SitCssStyle *style1,
                                                      SitCssStyle *style2,
                                                      SitBitmask    **changes,
                                                      SitCssAffects *affects);
void sit_css_animation_values_compute_changes_and_affects (SitCssStyle *style1,
                                                      SitCssStyle *style2,
                                                      SitBitmask    **changes,
                                                      SitCssAffects *affects);
void sit_css_transition_values_compute_changes_and_affects (SitCssStyle *style1,
                                                      SitCssStyle *style2,
                                                      SitBitmask    **changes,
                                                      SitCssAffects *affects);
void sit_css_size_values_compute_changes_and_affects (SitCssStyle *style1,
                                                      SitCssStyle *style2,
                                                      SitBitmask    **changes,
                                                      SitCssAffects *affects);
void sit_css_other_values_compute_changes_and_affects (SitCssStyle *style1,
                                                      SitCssStyle *style2,
                                                      SitBitmask    **changes,
                                                      SitCssAffects *affects);
void sit_css_custom_values_compute_changes_and_affects (SitCssStyle *style1,
                                                      SitCssStyle *style2,
                                                      SitBitmask    **changes,
                                                      SitCssAffects *affects);

G_END_DECLS

