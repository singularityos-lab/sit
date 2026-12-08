/* GTK - The GIMP Toolkit
 * Copyright (C) 2011 Benjamin Otte <otte@gnome.org>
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

#include <glib-object.h>
#include <sit/render.h>

#include <sit/sitenums.h>

G_BEGIN_DECLS

typedef struct _SitCssNode SitCssNode;
typedef struct _SitCssNodeDeclaration SitCssNodeDeclaration;
typedef struct _SitCssStyle SitCssStyle;
typedef struct _SitCssStaticStyle SitCssStaticStyle;

#define SIT_CSS_CHANGE_CLASS                          (1ULL <<  0)
#define SIT_CSS_CHANGE_NAME                           (1ULL <<  1)
#define SIT_CSS_CHANGE_ID                             (1ULL <<  2)
#define SIT_CSS_CHANGE_FIRST_CHILD                    (1ULL <<  3)
#define SIT_CSS_CHANGE_LAST_CHILD                     (1ULL <<  4)
#define SIT_CSS_CHANGE_NTH_CHILD                      (1ULL <<  5)
#define SIT_CSS_CHANGE_NTH_LAST_CHILD                 (1ULL <<  6)
#define SIT_CSS_CHANGE_STATE                          (1ULL <<  7)
#define SIT_CSS_CHANGE_HOVER                          (1ULL <<  8)
#define SIT_CSS_CHANGE_DISABLED                       (1ULL <<  9)
#define SIT_CSS_CHANGE_BACKDROP                       (1ULL << 10)
#define SIT_CSS_CHANGE_SELECTED                       (1ULL << 11)

#define SIT_CSS_CHANGE_SIBLING_SHIFT 12

#define SIT_CSS_CHANGE_SIBLING_CLASS                  (1ULL << 12)
#define SIT_CSS_CHANGE_SIBLING_NAME                   (1ULL << 13)
#define SIT_CSS_CHANGE_SIBLING_ID                     (1ULL << 14)
#define SIT_CSS_CHANGE_SIBLING_FIRST_CHILD            (1ULL << 15)
#define SIT_CSS_CHANGE_SIBLING_LAST_CHILD             (1ULL << 16)
#define SIT_CSS_CHANGE_SIBLING_NTH_CHILD              (1ULL << 17)
#define SIT_CSS_CHANGE_SIBLING_NTH_LAST_CHILD         (1ULL << 18)
#define SIT_CSS_CHANGE_SIBLING_STATE                  (1ULL << 19)
#define SIT_CSS_CHANGE_SIBLING_HOVER                  (1ULL << 20)
#define SIT_CSS_CHANGE_SIBLING_DISABLED               (1ULL << 21)
#define SIT_CSS_CHANGE_SIBLING_BACKDROP               (1ULL << 22)
#define SIT_CSS_CHANGE_SIBLING_SELECTED               (1ULL << 23)

#define SIT_CSS_CHANGE_PARENT_SHIFT (SIT_CSS_CHANGE_SIBLING_SHIFT + SIT_CSS_CHANGE_SIBLING_SHIFT)

#define SIT_CSS_CHANGE_PARENT_CLASS                   (1ULL << 24)
#define SIT_CSS_CHANGE_PARENT_NAME                    (1ULL << 25)
#define SIT_CSS_CHANGE_PARENT_ID                      (1ULL << 26)
#define SIT_CSS_CHANGE_PARENT_FIRST_CHILD             (1ULL << 27)
#define SIT_CSS_CHANGE_PARENT_LAST_CHILD              (1ULL << 28)
#define SIT_CSS_CHANGE_PARENT_NTH_CHILD               (1ULL << 29)
#define SIT_CSS_CHANGE_PARENT_NTH_LAST_CHILD          (1ULL << 30)
#define SIT_CSS_CHANGE_PARENT_STATE                   (1ULL << 31)
#define SIT_CSS_CHANGE_PARENT_HOVER                   (1ULL << 32)
#define SIT_CSS_CHANGE_PARENT_DISABLED                (1ULL << 33)
#define SIT_CSS_CHANGE_PARENT_BACKDROP                (1ULL << 34)
#define SIT_CSS_CHANGE_PARENT_SELECTED                (1ULL << 35)

#define SIT_CSS_CHANGE_PARENT_SIBLING_SHIFT (SIT_CSS_CHANGE_PARENT_SHIFT + SIT_CSS_CHANGE_SIBLING_SHIFT)

#define SIT_CSS_CHANGE_PARENT_SIBLING_CLASS           (1ULL << 36)
#define SIT_CSS_CHANGE_PARENT_SIBLING_NAME            (1ULL << 37)
#define SIT_CSS_CHANGE_PARENT_SIBLING_ID              (1ULL << 38)
#define SIT_CSS_CHANGE_PARENT_SIBLING_FIRST_CHILD     (1ULL << 39)
#define SIT_CSS_CHANGE_PARENT_SIBLING_LAST_CHILD      (1ULL << 40)
#define SIT_CSS_CHANGE_PARENT_SIBLING_NTH_CHILD       (1ULL << 41)
#define SIT_CSS_CHANGE_PARENT_SIBLING_NTH_LAST_CHILD  (1ULL << 42)
#define SIT_CSS_CHANGE_PARENT_SIBLING_STATE           (1ULL << 43)
#define SIT_CSS_CHANGE_PARENT_SIBLING_HOVER           (1ULL << 44)
#define SIT_CSS_CHANGE_PARENT_SIBLING_DISABLED        (1ULL << 45)
#define SIT_CSS_CHANGE_PARENT_SIBLING_BACKDROP        (1ULL << 46)
#define SIT_CSS_CHANGE_PARENT_SIBLING_SELECTED        (1ULL << 47)

/* add more */
#define SIT_CSS_CHANGE_SOURCE                         (1ULL << 48)
#define SIT_CSS_CHANGE_PARENT_STYLE                   (1ULL << 49)
#define SIT_CSS_CHANGE_TIMESTAMP                      (1ULL << 50)
#define SIT_CSS_CHANGE_ANIMATIONS                     (1ULL << 51)

#define SIT_CSS_CHANGE_RESERVED_BIT                   (1ULL << 62)

typedef guint64 SitCssChange;

#define SIT_CSS_CHANGE_POSITION (SIT_CSS_CHANGE_FIRST_CHILD | \
                                 SIT_CSS_CHANGE_LAST_CHILD  | \
                                 SIT_CSS_CHANGE_NTH_CHILD   | \
                                 SIT_CSS_CHANGE_NTH_LAST_CHILD)
#define SIT_CSS_CHANGE_SIBLING_POSITION (SIT_CSS_CHANGE_POSITION << SIT_CSS_CHANGE_SIBLING_SHIFT)

#define SIT_CSS_CHANGE_ANY_SELF (SIT_CSS_CHANGE_CLASS    | \
                                 SIT_CSS_CHANGE_NAME     | \
                                 SIT_CSS_CHANGE_ID       | \
                                 SIT_CSS_CHANGE_POSITION | \
                                 SIT_CSS_CHANGE_STATE    | \
                                 SIT_CSS_CHANGE_DISABLED | \
                                 SIT_CSS_CHANGE_BACKDROP | \
                                 SIT_CSS_CHANGE_SELECTED | \
                                 SIT_CSS_CHANGE_HOVER)
#define SIT_CSS_CHANGE_ANY_SIBLING (SIT_CSS_CHANGE_ANY_SELF << SIT_CSS_CHANGE_SIBLING_SHIFT)
#define SIT_CSS_CHANGE_ANY_PARENT (SIT_CSS_CHANGE_ANY_SELF << SIT_CSS_CHANGE_PARENT_SHIFT)
#define SIT_CSS_CHANGE_ANY_PARENT_SIBLING (SIT_CSS_CHANGE_ANY_SELF << SIT_CSS_CHANGE_PARENT_SIBLING_SHIFT)

#define SIT_CSS_CHANGE_ANY (SIT_CSS_CHANGE_ANY_SELF           | \
                            SIT_CSS_CHANGE_ANY_SIBLING        | \
                            SIT_CSS_CHANGE_ANY_PARENT         | \
                            SIT_CSS_CHANGE_ANY_PARENT_SIBLING | \
                            SIT_CSS_CHANGE_SOURCE             | \
                            SIT_CSS_CHANGE_PARENT_STYLE       | \
                            SIT_CSS_CHANGE_TIMESTAMP          | \
                            SIT_CSS_CHANGE_ANIMATIONS)

/*
 * SitCssAffects:
 * @SIT_CSS_AFFECTS_CONTENT: The content rendering is affected.
 *   This does not include things that affect the font. For those,
 *   see @SIT_CSS_AFFECTS_TEXT.
 * @SIT_CSS_AFFECTS_BACKGROUND: The background rendering is affected.
 * @SIT_CSS_AFFECTS_BORDER: The border styling is affected.
 * @SIT_CSS_AFFECTS_TEXT_ATTRS: Text attributes are affected.
 * @SIT_CSS_AFFECTS_TEXT_SIZE: Text size is affected.
 * @SIT_CSS_AFFECTS_TEXT_CONTENT: Text rendering is affected, but size or
 *   attributes are not.
 * @SIT_CSS_AFFECTS_ICON_SIZE: Icon size is affected.
 * @SIT_CSS_AFFECTS_ICON_TEXTURE: The icon texture has changed and needs to be
 *   reloaded.
 * @SIT_CSS_AFFECTS_ICON_REDRAW: Icons need to be redrawn (both symbolic and
 *   non-symbolic).
 * @SIT_CSS_AFFECTS_ICON_REDRAW_SYMBOLIC: Symbolic icons need to be redrawn.
 * @SIT_CSS_AFFECTS_OUTLINE: The outline styling is affected.
 * @SIT_CSS_AFFECTS_SIZE: Changes in this property may have an effect
 *   on the allocated size of the element. Changes in these properties
 *   should cause a recomputation of the element's allocated size.
 * @SIT_CSS_AFFECTS_POSTEFFECT: An effect is applied after drawing that changes
 * @SIT_CSS_AFFECTS_TEXT: Affects anything related to text rendering.
 * @SIT_CSS_AFFECTS_REDRAW: Affects anything that requires redraw.
 * @SIT_CSS_AFFECTS_TRANSFORM: Affects the element transformation.
 *
 * The generic effects that a CSS property can have. If a value is
 * set, then the property will have an influence on that feature.
 *
 * Note that multiple values can be set.
 */
typedef enum {
  SIT_CSS_AFFECTS_CONTENT              = (1 << 0),
  SIT_CSS_AFFECTS_BACKGROUND           = (1 << 1),
  SIT_CSS_AFFECTS_BORDER               = (1 << 2),
  SIT_CSS_AFFECTS_TEXT_ATTRS           = (1 << 3),
  SIT_CSS_AFFECTS_TEXT_SIZE            = (1 << 4),
  SIT_CSS_AFFECTS_TEXT_CONTENT         = (1 << 5),
  SIT_CSS_AFFECTS_ICON_SIZE            = (1 << 6),
  SIT_CSS_AFFECTS_ICON_TEXTURE         = (1 << 7),
  SIT_CSS_AFFECTS_ICON_REDRAW          = (1 << 8),
  SIT_CSS_AFFECTS_ICON_REDRAW_SYMBOLIC = (1 << 9),
  SIT_CSS_AFFECTS_OUTLINE              = (1 << 10),
  SIT_CSS_AFFECTS_SIZE                 = (1 << 11),
  SIT_CSS_AFFECTS_POSTEFFECT           = (1 << 12),
  SIT_CSS_AFFECTS_TRANSFORM            = (1 << 13),
} SitCssAffects;

#define SIT_CSS_AFFECTS_REDRAW (SIT_CSS_AFFECTS_CONTENT |       \
                                SIT_CSS_AFFECTS_BACKGROUND |    \
                                SIT_CSS_AFFECTS_BORDER |        \
                                SIT_CSS_AFFECTS_OUTLINE |       \
                                SIT_CSS_AFFECTS_POSTEFFECT)

#define SIT_CSS_AFFECTS_TEXT (SIT_CSS_AFFECTS_TEXT_SIZE | \
                              SIT_CSS_AFFECTS_TEXT_CONTENT)


enum { /*< skip >*/
  SIT_CSS_PROPERTY_COLOR,
  SIT_CSS_PROPERTY_DPI,
  SIT_CSS_PROPERTY_FONT_SIZE,
  SIT_CSS_PROPERTY_ICON_PALETTE,
  SIT_CSS_PROPERTY_BACKGROUND_COLOR,
  SIT_CSS_PROPERTY_FONT_FAMILY,
  SIT_CSS_PROPERTY_FONT_STYLE,
  SIT_CSS_PROPERTY_FONT_WEIGHT,
  SIT_CSS_PROPERTY_FONT_STRETCH,
  SIT_CSS_PROPERTY_LETTER_SPACING,
  SIT_CSS_PROPERTY_TEXT_DECORATION_LINE,
  SIT_CSS_PROPERTY_TEXT_DECORATION_COLOR,
  SIT_CSS_PROPERTY_TEXT_DECORATION_STYLE,
  SIT_CSS_PROPERTY_TEXT_TRANSFORM,
  SIT_CSS_PROPERTY_FONT_KERNING,
  SIT_CSS_PROPERTY_FONT_VARIANT_LIGATURES,
  SIT_CSS_PROPERTY_FONT_VARIANT_POSITION,
  SIT_CSS_PROPERTY_FONT_VARIANT_CAPS,
  SIT_CSS_PROPERTY_FONT_VARIANT_NUMERIC,
  SIT_CSS_PROPERTY_FONT_VARIANT_ALTERNATES,
  SIT_CSS_PROPERTY_FONT_VARIANT_EAST_ASIAN,
  SIT_CSS_PROPERTY_TEXT_SHADOW,
  SIT_CSS_PROPERTY_BOX_SHADOW,
  SIT_CSS_PROPERTY_MARGIN_TOP,
  SIT_CSS_PROPERTY_MARGIN_LEFT,
  SIT_CSS_PROPERTY_MARGIN_BOTTOM,
  SIT_CSS_PROPERTY_MARGIN_RIGHT,
  SIT_CSS_PROPERTY_PADDING_TOP,
  SIT_CSS_PROPERTY_PADDING_LEFT,
  SIT_CSS_PROPERTY_PADDING_BOTTOM,
  SIT_CSS_PROPERTY_PADDING_RIGHT,
  SIT_CSS_PROPERTY_BORDER_TOP_STYLE,
  SIT_CSS_PROPERTY_BORDER_TOP_WIDTH,
  SIT_CSS_PROPERTY_BORDER_LEFT_STYLE,
  SIT_CSS_PROPERTY_BORDER_LEFT_WIDTH,
  SIT_CSS_PROPERTY_BORDER_BOTTOM_STYLE,
  SIT_CSS_PROPERTY_BORDER_BOTTOM_WIDTH,
  SIT_CSS_PROPERTY_BORDER_RIGHT_STYLE,
  SIT_CSS_PROPERTY_BORDER_RIGHT_WIDTH,
  SIT_CSS_PROPERTY_BORDER_TOP_LEFT_RADIUS,
  SIT_CSS_PROPERTY_BORDER_TOP_RIGHT_RADIUS,
  SIT_CSS_PROPERTY_BORDER_BOTTOM_RIGHT_RADIUS,
  SIT_CSS_PROPERTY_BORDER_BOTTOM_LEFT_RADIUS,
  SIT_CSS_PROPERTY_OUTLINE_STYLE,
  SIT_CSS_PROPERTY_OUTLINE_WIDTH,
  SIT_CSS_PROPERTY_OUTLINE_OFFSET,
  SIT_CSS_PROPERTY_BACKGROUND_CLIP,
  SIT_CSS_PROPERTY_BACKGROUND_ORIGIN,
  SIT_CSS_PROPERTY_BACKGROUND_SIZE,
  SIT_CSS_PROPERTY_BACKGROUND_POSITION,
  SIT_CSS_PROPERTY_BORDER_TOP_COLOR,
  SIT_CSS_PROPERTY_BORDER_RIGHT_COLOR,
  SIT_CSS_PROPERTY_BORDER_BOTTOM_COLOR,
  SIT_CSS_PROPERTY_BORDER_LEFT_COLOR,
  SIT_CSS_PROPERTY_OUTLINE_COLOR,
  SIT_CSS_PROPERTY_BACKGROUND_REPEAT,
  SIT_CSS_PROPERTY_BACKGROUND_IMAGE,
  SIT_CSS_PROPERTY_BACKGROUND_BLEND_MODE,
  SIT_CSS_PROPERTY_BORDER_IMAGE_SOURCE,
  SIT_CSS_PROPERTY_BORDER_IMAGE_REPEAT,
  SIT_CSS_PROPERTY_BORDER_IMAGE_SLICE,
  SIT_CSS_PROPERTY_BORDER_IMAGE_WIDTH,
  SIT_CSS_PROPERTY_ICON_SOURCE,
  SIT_CSS_PROPERTY_ICON_SIZE,
  SIT_CSS_PROPERTY_ICON_SHADOW,
  SIT_CSS_PROPERTY_ICON_STYLE,
  SIT_CSS_PROPERTY_ICON_TRANSFORM,
  SIT_CSS_PROPERTY_ICON_FILTER,
  SIT_CSS_PROPERTY_ICON_WEIGHT,
  SIT_CSS_PROPERTY_BORDER_SPACING,
  SIT_CSS_PROPERTY_TRANSFORM,
  SIT_CSS_PROPERTY_TRANSFORM_ORIGIN,
  SIT_CSS_PROPERTY_MIN_WIDTH,
  SIT_CSS_PROPERTY_MIN_HEIGHT,
  SIT_CSS_PROPERTY_TRANSITION_PROPERTY,
  SIT_CSS_PROPERTY_TRANSITION_DURATION,
  SIT_CSS_PROPERTY_TRANSITION_TIMING_FUNCTION,
  SIT_CSS_PROPERTY_TRANSITION_DELAY,
  SIT_CSS_PROPERTY_ANIMATION_NAME,
  SIT_CSS_PROPERTY_ANIMATION_DURATION,
  SIT_CSS_PROPERTY_ANIMATION_TIMING_FUNCTION,
  SIT_CSS_PROPERTY_ANIMATION_ITERATION_COUNT,
  SIT_CSS_PROPERTY_ANIMATION_DIRECTION,
  SIT_CSS_PROPERTY_ANIMATION_PLAY_STATE,
  SIT_CSS_PROPERTY_ANIMATION_DELAY,
  SIT_CSS_PROPERTY_ANIMATION_FILL_MODE,
  SIT_CSS_PROPERTY_OPACITY,
  SIT_CSS_PROPERTY_BACKDROP_FILTER,
  SIT_CSS_PROPERTY_FILTER,
  SIT_CSS_PROPERTY_CARET_COLOR,
  SIT_CSS_PROPERTY_SECONDARY_CARET_COLOR,
  SIT_CSS_PROPERTY_FONT_FEATURE_SETTINGS,
  SIT_CSS_PROPERTY_FONT_VARIATION_SETTINGS,
  SIT_CSS_PROPERTY_LINE_HEIGHT,
  /* add more */
  SIT_CSS_PROPERTY_N_PROPERTIES,
  SIT_CSS_PROPERTY_CUSTOM,
};

enum {
  SIT_CSS_SHORTHAND_PROPERTY_FONT,
  SIT_CSS_SHORTHAND_PROPERTY_MARGIN,
  SIT_CSS_SHORTHAND_PROPERTY_PADDING,
  SIT_CSS_SHORTHAND_PROPERTY_BORDER_WIDTH,
  SIT_CSS_SHORTHAND_PROPERTY_BORDER_RADIUS,
  SIT_CSS_SHORTHAND_PROPERTY_BORDER_COLOR,
  SIT_CSS_SHORTHAND_PROPERTY_BORDER_STYLE,
  SIT_CSS_SHORTHAND_PROPERTY_BORDER_IMAGE,
  SIT_CSS_SHORTHAND_PROPERTY_BORDER_TOP,
  SIT_CSS_SHORTHAND_PROPERTY_BORDER_RIGHT,
  SIT_CSS_SHORTHAND_PROPERTY_BORDER_BOTTOM,
  SIT_CSS_SHORTHAND_PROPERTY_BORDER_LEFT,
  SIT_CSS_SHORTHAND_PROPERTY_BORDER,
  SIT_CSS_SHORTHAND_PROPERTY_OUTLINE,
  SIT_CSS_SHORTHAND_PROPERTY_BACKGROUND,
  SIT_CSS_SHORTHAND_PROPERTY_TRANSITION,
  SIT_CSS_SHORTHAND_PROPERTY_ANIMATION,
  SIT_CSS_SHORTHAND_PROPERTY_TEXT_DECORATION,
  SIT_CSS_SHORTHAND_PROPERTY_FONT_VARIANT,
  SIT_CSS_SHORTHAND_PROPERTY_ALL,
  /* add more */
  SIT_CSS_SHORTHAND_PROPERTY_N_PROPERTIES,
};

typedef enum /*< skip >*/ {
  SIT_CSS_AREA_BORDER_BOX,
  SIT_CSS_AREA_PADDING_BOX,
  SIT_CSS_AREA_CONTENT_BOX
} SitCssArea;

typedef enum /*< skip >*/ {
  SIT_CSS_DIRECTION_NORMAL,
  SIT_CSS_DIRECTION_REVERSE,
  SIT_CSS_DIRECTION_ALTERNATE,
  SIT_CSS_DIRECTION_ALTERNATE_REVERSE
} SitCssDirection;

typedef enum /*< skip >*/ {
  SIT_CSS_PLAY_STATE_RUNNING,
  SIT_CSS_PLAY_STATE_PAUSED
} SitCssPlayState;

typedef enum /*< skip >*/ {
  SIT_CSS_FILL_NONE,
  SIT_CSS_FILL_FORWARDS,
  SIT_CSS_FILL_BACKWARDS,
  SIT_CSS_FILL_BOTH
} SitCssFillMode;

typedef enum /*< skip >*/ {
  SIT_CSS_ICON_STYLE_REQUESTED,
  SIT_CSS_ICON_STYLE_REGULAR,
  SIT_CSS_ICON_STYLE_SYMBOLIC
} SitCssIconStyle;

typedef enum /*< skip >*/ {
  /* relative font sizes */
  SIT_CSS_FONT_SIZE_SMALLER,
  SIT_CSS_FONT_SIZE_LARGER,
  /* absolute font sizes */
  SIT_CSS_FONT_SIZE_XX_SMALL,
  SIT_CSS_FONT_SIZE_X_SMALL,
  SIT_CSS_FONT_SIZE_SMALL,
  SIT_CSS_FONT_SIZE_MEDIUM,
  SIT_CSS_FONT_SIZE_LARGE,
  SIT_CSS_FONT_SIZE_X_LARGE,
  SIT_CSS_FONT_SIZE_XX_LARGE
} SitCssFontSize;

typedef enum /*< skip >*/ {
  SIT_CSS_TEXT_DECORATION_LINE_NONE         = 1 << 0,
  SIT_CSS_TEXT_DECORATION_LINE_UNDERLINE    = 1 << 1,
  SIT_CSS_TEXT_DECORATION_LINE_OVERLINE     = 1 << 2,
  SIT_CSS_TEXT_DECORATION_LINE_LINE_THROUGH = 1 << 3
} SitTextDecorationLine;

typedef enum /*< skip >*/ {
  SIT_CSS_TEXT_DECORATION_STYLE_SOLID,
  SIT_CSS_TEXT_DECORATION_STYLE_DOUBLE,
  SIT_CSS_TEXT_DECORATION_STYLE_WAVY
} SitTextDecorationStyle;

typedef enum /*< skip >*/ {
  SIT_CSS_TEXT_TRANSFORM_NONE,
  SIT_CSS_TEXT_TRANSFORM_LOWERCASE,
  SIT_CSS_TEXT_TRANSFORM_UPPERCASE,
  SIT_CSS_TEXT_TRANSFORM_CAPITALIZE,
} SitTextTransform;

/* for the order in arrays */
typedef enum /*< skip >*/ {
  SIT_CSS_TOP,
  SIT_CSS_RIGHT,
  SIT_CSS_BOTTOM,
  SIT_CSS_LEFT
} SitCssSide;

typedef enum /*< skip >*/ {
  SIT_CSS_DIMENSION_PERCENTAGE,
  SIT_CSS_DIMENSION_NUMBER,
  SIT_CSS_DIMENSION_LENGTH,
  SIT_CSS_DIMENSION_ANGLE,
  SIT_CSS_DIMENSION_TIME
} SitCssDimension;

typedef enum /*< skip >*/ {
  /* CSS term: <number> */
  SIT_CSS_NUMBER,
  /* CSS term: <percentage> */
  SIT_CSS_PERCENT,
  /* CSS term: <length> */
  SIT_CSS_PX,
  SIT_CSS_PT,
  SIT_CSS_EM,
  SIT_CSS_EX,
  SIT_CSS_REM,
  SIT_CSS_PC,
  SIT_CSS_IN,
  SIT_CSS_CM,
  SIT_CSS_MM,
  /* CSS term: <angle> */
  SIT_CSS_RAD,
  SIT_CSS_DEG,
  SIT_CSS_GRAD,
  SIT_CSS_TURN,
  /* CSS term: <time> */
  SIT_CSS_S,
  SIT_CSS_MS,
} SitCssUnit;

typedef enum /*< skip >*/ {
  SIT_CSS_FONT_KERNING_AUTO,
  SIT_CSS_FONT_KERNING_NORMAL,
  SIT_CSS_FONT_KERNING_NONE
} SitCssFontKerning;

typedef enum /*< skip >*/ {
  SIT_CSS_FONT_VARIANT_LIGATURE_NORMAL                     = 1 << 0,
  SIT_CSS_FONT_VARIANT_LIGATURE_NONE                       = 1 << 1,
  SIT_CSS_FONT_VARIANT_LIGATURE_COMMON_LIGATURES           = 1 << 2,
  SIT_CSS_FONT_VARIANT_LIGATURE_NO_COMMON_LIGATURES        = 1 << 3,
  SIT_CSS_FONT_VARIANT_LIGATURE_DISCRETIONARY_LIGATURES    = 1 << 4,
  SIT_CSS_FONT_VARIANT_LIGATURE_NO_DISCRETIONARY_LIGATURES = 1 << 5,
  SIT_CSS_FONT_VARIANT_LIGATURE_HISTORICAL_LIGATURES       = 1 << 6,
  SIT_CSS_FONT_VARIANT_LIGATURE_NO_HISTORICAL_LIGATURES    = 1 << 7,
  SIT_CSS_FONT_VARIANT_LIGATURE_CONTEXTUAL                 = 1 << 8,
  SIT_CSS_FONT_VARIANT_LIGATURE_NO_CONTEXTUAL              = 1 << 9
} SitCssFontVariantLigature;

typedef enum /*< skip >*/ {
  SIT_CSS_FONT_VARIANT_POSITION_NORMAL,
  SIT_CSS_FONT_VARIANT_POSITION_SUB,
  SIT_CSS_FONT_VARIANT_POSITION_SUPER
} SitCssFontVariantPosition;

typedef enum /*< skip >*/ {
  SIT_CSS_FONT_VARIANT_NUMERIC_NORMAL             = 1 << 0,
  SIT_CSS_FONT_VARIANT_NUMERIC_LINING_NUMS        = 1 << 1,
  SIT_CSS_FONT_VARIANT_NUMERIC_OLDSTYLE_NUMS      = 1 << 2,
  SIT_CSS_FONT_VARIANT_NUMERIC_PROPORTIONAL_NUMS  = 1 << 3,
  SIT_CSS_FONT_VARIANT_NUMERIC_TABULAR_NUMS       = 1 << 4,
  SIT_CSS_FONT_VARIANT_NUMERIC_DIAGONAL_FRACTIONS = 1 << 5,
  SIT_CSS_FONT_VARIANT_NUMERIC_STACKED_FRACTIONS  = 1 << 6,
  SIT_CSS_FONT_VARIANT_NUMERIC_ORDINAL            = 1 << 7,
  SIT_CSS_FONT_VARIANT_NUMERIC_SLASHED_ZERO       = 1 << 8
} SitCssFontVariantNumeric;

typedef enum /*< skip >*/ {
  SIT_CSS_FONT_VARIANT_CAPS_NORMAL,
  SIT_CSS_FONT_VARIANT_CAPS_SMALL_CAPS,
  SIT_CSS_FONT_VARIANT_CAPS_ALL_SMALL_CAPS,
  SIT_CSS_FONT_VARIANT_CAPS_PETITE_CAPS,
  SIT_CSS_FONT_VARIANT_CAPS_ALL_PETITE_CAPS,
  SIT_CSS_FONT_VARIANT_CAPS_UNICASE,
  SIT_CSS_FONT_VARIANT_CAPS_TITLING_CAPS
} SitCssFontVariantCaps;

typedef enum /*< skip >*/ {
  SIT_CSS_FONT_VARIANT_ALTERNATE_NORMAL,
  SIT_CSS_FONT_VARIANT_ALTERNATE_HISTORICAL_FORMS
} SitCssFontVariantAlternate;

typedef enum /*< skip >*/ {
  SIT_CSS_FONT_VARIANT_EAST_ASIAN_NORMAL       = 1 << 0,
  SIT_CSS_FONT_VARIANT_EAST_ASIAN_JIS78        = 1 << 1,
  SIT_CSS_FONT_VARIANT_EAST_ASIAN_JIS83        = 1 << 2,
  SIT_CSS_FONT_VARIANT_EAST_ASIAN_JIS90        = 1 << 3,
  SIT_CSS_FONT_VARIANT_EAST_ASIAN_JIS04        = 1 << 4,
  SIT_CSS_FONT_VARIANT_EAST_ASIAN_SIMPLIFIED   = 1 << 5,
  SIT_CSS_FONT_VARIANT_EAST_ASIAN_TRADITIONAL  = 1 << 6,
  SIT_CSS_FONT_VARIANT_EAST_ASIAN_FULL_WIDTH   = 1 << 7,
  SIT_CSS_FONT_VARIANT_EAST_ASIAN_PROPORTIONAL = 1 << 8,
  SIT_CSS_FONT_VARIANT_EAST_ASIAN_RUBY         = 1 << 9
} SitCssFontVariantEastAsian;

static inline SitCssChange
_sit_css_change_for_sibling (SitCssChange match)
{
#define BASE_STATES ( SIT_CSS_CHANGE_CLASS \
                    | SIT_CSS_CHANGE_NAME \
                    | SIT_CSS_CHANGE_ID \
                    | SIT_CSS_CHANGE_FIRST_CHILD \
                    | SIT_CSS_CHANGE_LAST_CHILD \
                    | SIT_CSS_CHANGE_NTH_CHILD \
                    | SIT_CSS_CHANGE_NTH_LAST_CHILD \
                    | SIT_CSS_CHANGE_STATE \
                    | SIT_CSS_CHANGE_HOVER \
                    | SIT_CSS_CHANGE_DISABLED \
                    | SIT_CSS_CHANGE_SELECTED \
                    | SIT_CSS_CHANGE_BACKDROP)

#define KEEP_STATES ( ~(BASE_STATES|SIT_CSS_CHANGE_SOURCE|SIT_CSS_CHANGE_PARENT_STYLE) \
                    | SIT_CSS_CHANGE_NTH_CHILD \
                    | SIT_CSS_CHANGE_NTH_LAST_CHILD)

  return (match & KEEP_STATES) | ((match & BASE_STATES) << SIT_CSS_CHANGE_SIBLING_SHIFT);

#undef BASE_STATES
#undef KEEP_STATES
}

static inline SitCssChange
_sit_css_change_for_child (SitCssChange match)
{
#define BASE_STATES ( SIT_CSS_CHANGE_CLASS \
                    | SIT_CSS_CHANGE_NAME \
                    | SIT_CSS_CHANGE_ID \
                    | SIT_CSS_CHANGE_FIRST_CHILD \
                    | SIT_CSS_CHANGE_LAST_CHILD \
                    | SIT_CSS_CHANGE_NTH_CHILD \
                    | SIT_CSS_CHANGE_NTH_LAST_CHILD \
                    | SIT_CSS_CHANGE_STATE \
                    | SIT_CSS_CHANGE_HOVER \
                    | SIT_CSS_CHANGE_DISABLED \
                    | SIT_CSS_CHANGE_BACKDROP \
                    | SIT_CSS_CHANGE_SELECTED \
                    | SIT_CSS_CHANGE_SIBLING_CLASS \
                    | SIT_CSS_CHANGE_SIBLING_NAME \
                    | SIT_CSS_CHANGE_SIBLING_ID \
                    | SIT_CSS_CHANGE_SIBLING_FIRST_CHILD \
                    | SIT_CSS_CHANGE_SIBLING_LAST_CHILD \
                    | SIT_CSS_CHANGE_SIBLING_NTH_CHILD \
                    | SIT_CSS_CHANGE_SIBLING_NTH_LAST_CHILD \
                    | SIT_CSS_CHANGE_SIBLING_STATE \
                    | SIT_CSS_CHANGE_SIBLING_HOVER \
                    | SIT_CSS_CHANGE_SIBLING_DISABLED \
                    | SIT_CSS_CHANGE_SIBLING_BACKDROP \
                    | SIT_CSS_CHANGE_SIBLING_SELECTED)

#define KEEP_STATES (~(BASE_STATES|SIT_CSS_CHANGE_SOURCE|SIT_CSS_CHANGE_PARENT_STYLE))

  return (match & KEEP_STATES) | ((match & BASE_STATES) << SIT_CSS_CHANGE_PARENT_SHIFT);

#undef BASE_STATES
#undef KEEP_STATES
}

SitCssDimension         sit_css_unit_get_dimension               (SitCssUnit         unit) G_GNUC_CONST;

char *                  sit_css_change_to_string                 (SitCssChange       change) G_GNUC_MALLOC;
void                    sit_css_change_print                     (SitCssChange       change,
                                                                  GString           *string);

const char *            sit_css_pseudoclass_name                 (SitStateFlags      flags) G_GNUC_CONST;

/* These hash functions are selected so they achieve 2 things:
 * 1. collision free among each other
 *    Hashing the CSS selectors "button", ".button" and "#button" should give different results.
 *    So we multiply the hash values with distinct prime numbers.
 * 2. generate small numbers
 *    It's why the code uses quarks instead of interned strings. Interned strings are random
 *    pointers, quarks are numbers increasing from 0.
 * Both of these goals should achieve a bloom filter for selector matching that is as free
 * of collisions as possible.
 */
static inline guint
sit_css_hash_class (GQuark klass)
{
  return klass * 5;
}
static inline guint
sit_css_hash_name (GQuark name)
{
  return name * 7;
}
static inline guint
sit_css_hash_id (GQuark id)
{
  return id * 11;
}

typedef enum {
  SIT_CSS_COLOR_SPACE_SRGB,
  SIT_CSS_COLOR_SPACE_SRGB_LINEAR,
  SIT_CSS_COLOR_SPACE_HSL,
  SIT_CSS_COLOR_SPACE_HWB,
  SIT_CSS_COLOR_SPACE_OKLAB,
  SIT_CSS_COLOR_SPACE_OKLCH,
  SIT_CSS_COLOR_SPACE_DISPLAY_P3,
  SIT_CSS_COLOR_SPACE_XYZ,
  SIT_CSS_COLOR_SPACE_REC2020,
  SIT_CSS_COLOR_SPACE_REC2100_PQ,
} SitCssColorSpace;

typedef enum
{
  SIT_CSS_HUE_INTERPOLATION_SHORTER,
  SIT_CSS_HUE_INTERPOLATION_LONGER,
  SIT_CSS_HUE_INTERPOLATION_INCREASING,
  SIT_CSS_HUE_INTERPOLATION_DECREASING,
} SitCssHueInterpolation;


G_END_DECLS
