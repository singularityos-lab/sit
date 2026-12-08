/* sitcolorstate.c
 *
 * Copyright 2024 Matthias Clasen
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

#define SIT_COLOR_STATE_IMPL
#include "sitcolorstateprivate.h"

#include <math.h>

#include "sitcolordefs.h"

#include <glib/gi18n-lib.h>

/**
 * SitColorState:
 *
 * Provides information to interpret colors and pixels in a variety of ways.
 *
 * They are also known as
 * [*color spaces*](https://en.wikipedia.org/wiki/Color_space).
 *
 * Crucially, SIT knows how to convert colors from one color
 * state to another.
 *
 * `SitColorState` objects are immutable and therefore threadsafe.
 *
 * Since: 4.16
 */

G_DEFINE_BOXED_TYPE (SitColorState, sit_color_state,
                     sit_color_state_ref, sit_color_state_unref);

/* {{{ Public API */

/**
 * sit_color_state_ref:
 * @self: a `SitColorState`
 *
 * Increase the reference count of @self.
 *
 * Returns: the object that was passed in
 *
 * Since: 4.16
 */
SitColorState *
(sit_color_state_ref) (SitColorState *self)
{
  return _sit_color_state_ref (self);
}

/**
 * sit_color_state_unref:
 * @self:a `SitColorState`
 *
 * Decrease the reference count of @self.
 *
 * Unless @self is static, it will be freed
 * when the reference count reaches zero.
 *
 * Since: 4.16
 */
void
(sit_color_state_unref) (SitColorState *self)
{
  _sit_color_state_unref (self);
}

/**
 * sit_color_state_get_srgb:
 *
 * Returns the color state object representing the sRGB color space.
 *
 * This color state uses the primaries defined by BT.709-6 and the transfer function
 * defined by IEC 61966-2-1.
 *
 * It is equivalent to the [Cicp](class.CicpParams.html) tuple 1/13/0/1.
 *
 * See e.g. [the CSS Color Module](https://www.w3.org/TR/css-color-4/#predefined-sRGB)
 * for details about this colorstate.
 *
 * Returns: the color state object for sRGB
 *
 * Since: 4.16
 */
SitColorState *
sit_color_state_get_srgb (void)
{
  return SIT_COLOR_STATE_SRGB;
}

/**
 * sit_color_state_get_srgb_linear:
 *
 * Returns the color state object representing the linearized sRGB color space.
 *
 * This color state uses the primaries defined by BT.709-6 and a linear transfer function.
 *
 * It is equivalent to the [Cicp](class.CicpParams.html) tuple 1/8/0/1.
 *
 * See e.g. [the CSS Color Module](https://www.w3.org/TR/css-color-4/#predefined-sRGB-linear)
 * for details about this colorstate.
 *
 * Returns: the color state object for linearized sRGB
 *
 * Since: 4.16
 */
SitColorState *
sit_color_state_get_srgb_linear (void)
{
  return SIT_COLOR_STATE_SRGB_LINEAR;
}

/**
 * sit_color_state_get_rec2100_pq:
 *
 * Returns the color state object representing the rec2100-pq color space.
 *
 * This color state uses the primaries defined by BT.2020-2 and BT.2100-0 and the transfer
 * function defined by SMPTE ST 2084 and BT.2100-2.
 *
 * It is equivalent to the [Cicp](class.CicpParams.html) tuple 9/16/0/1.
 *
 * See e.g. [the CSS HDR Module](https://drafts.csswg.org/css-color-hdr/#valdef-color-rec2100-pq)
 * for details about this colorstate.
 *
 * Returns: the color state object for rec2100-pq
 *
 * Since: 4.16
 */
SitColorState *
sit_color_state_get_rec2100_pq (void)
{
  return SIT_COLOR_STATE_REC2100_PQ;
}

/**
 * sit_color_state_get_rec2100_linear:
 *
 * Returns the color state object representing the linear rec2100 color space.
 *
 * This color state uses the primaries defined by BT.2020-2 and BT.2100-0 and a linear
 * transfer function.
 *
 * It is equivalent to the [Cicp](class.CicpParams.html) tuple 9/8/0/1.
 *
 * See e.g. [the CSS HDR Module](https://drafts.csswg.org/css-color-hdr/#valdef-color-rec2100-linear)
 * for details about this colorstate.
 *
 * Returns: the color state object for linearized rec2100
 *
 * Since: 4.16
 */
SitColorState *
sit_color_state_get_rec2100_linear (void)
{
  return SIT_COLOR_STATE_REC2100_LINEAR;
}

/**
 * sit_color_state_get_oklab:
 *
 * Returns the color state object representing the oklab color space.
 *
 * This is a perceptually uniform color state.
 *
 * Returns: the color state object for oklab
 *
 * Since: 4.18
 */
SitColorState *
sit_color_state_get_oklab (void)
{
  return SIT_COLOR_STATE_OKLAB;
}

/**
 * sit_color_state_get_oklch:
 *
 * Returns the color state object representing the oklch color space.
 *
 * This is the polar variant of oklab, in which the hue is encoded as
 * a polar coordinate.
 *
 * Returns: the color state object for oklch
 *
 * Since: 4.18
 */
SitColorState *
sit_color_state_get_oklch (void)
{
  return SIT_COLOR_STATE_OKLCH;
}

/**
 * sit_color_state_equal:
 * @self: a `SitColorState`
 * @other: another `SitColorStatee`
 *
 * Compares two `SitColorStates` for equality.
 *
 * Note that this function is not guaranteed to be perfect and two objects
 * describing the same color state may compare not equal. However, different
 * color states will never compare equal.
 *
 * Returns: %TRUE if the two color states compare equal
 *
 * Since: 4.16
 */
gboolean
(sit_color_state_equal) (SitColorState *self,
                         SitColorState *other)
{
  return _sit_color_state_equal (self, other);
}

/**
 * sit_color_state_equivalent:
 * @self: a `SitColorState`
 * @other: another `SitColorStatee`
 *
 * Compares two `SitColorStates` for equivalence.
 *
 * Two objects that represent the same color state should be equivalent,
 * even though they may not be equal in the sense of [method@Sit.ColorState.equal].
 *
 * Returns: %TRUE if the two color states are equivalent
 *
 * Since: 4.20
 */
gboolean
(sit_color_state_equivalent) (SitColorState *self,
                              SitColorState *other)
{
  return _sit_color_state_equivalent (self, other);
}

/**
 * sit_color_state_create_cicp_params:
 * @self: a `SitColorState`
 *
 * Create a [class@Sit.CicpParams] representing the colorstate.
 *
 * It is not guaranteed that every `SitColorState` can be
 * represented with Cicp parameters. If that is the case,
 * this function returns `NULL`.
 *
 * Returns: (transfer full) (nullable): A new [class@Sit.CicpParams]
 *
 * Since: 4.16
 */
SitCicpParams *
sit_color_state_create_cicp_params (SitColorState *self)
{
  const SitCicp *cicp = sit_color_state_get_cicp (self);

  if (cicp)
    return sit_cicp_params_new_for_cicp (cicp);

  return NULL;
}

/* }}} */
/* {{{ Conversion functions */

typedef float (* SitTransferFunc) (float v);
typedef void  (* SitConvertFunc)  (SitColorState *self,
                                   float          values[4]);
typedef const float SitColorMatrix[9];

#define IDENTITY ((float*)0)
#define NONE ((SitTransferFunc)0)

#define CONVERT_FUNC(name) \
static void \
sit_convert_ ## name (SitColorState  *self, \
                      float         (*values)[4], \
                      gsize           n_values) \
{ \
  for (gsize i = 0; i < n_values; i++) \
    { \
      name (self, values[i]); \
    } \
}

#define TRANSFORM(name, eotf, matrix, nonlinear, matrix2, oetf) \
static inline void \
name (SitColorState  *self, \
      float           values[4]) \
{ \
  if (eotf != NONE) \
    { \
      values[0] = eotf (values[0]); \
      values[1] = eotf (values[1]); \
      values[2] = eotf (values[2]); \
    } \
  if (matrix != IDENTITY) \
    { \
      float res[3]; \
      res[0] = matrix[0] * values[0] + matrix[1] * values[1] + matrix[2] * values[2]; \
      res[1] = matrix[3] * values[0] + matrix[4] * values[1] + matrix[5] * values[2]; \
      res[2] = matrix[6] * values[0] + matrix[7] * values[1] + matrix[8] * values[2]; \
      values[0] = res[0]; \
      values[1] = res[1]; \
      values[2] = res[2]; \
    } \
  if (nonlinear != NONE) \
    { \
      values[0] = nonlinear (values[0]); \
      values[1] = nonlinear (values[1]); \
      values[2] = nonlinear (values[2]); \
    } \
  if (matrix2 != IDENTITY) \
    { \
      float res[3]; \
      res[0] = matrix2[0] * values[0] + matrix2[1] * values[1] + matrix2[2] * values[2]; \
      res[1] = matrix2[3] * values[0] + matrix2[4] * values[1] + matrix2[5] * values[2]; \
      res[2] = matrix2[6] * values[0] + matrix2[7] * values[1] + matrix2[8] * values[2]; \
      values[0] = res[0]; \
      values[1] = res[1]; \
      values[2] = res[2]; \
    } \
  if (oetf != NONE) \
    { \
      values[0] = oetf (values[0]); \
      values[1] = oetf (values[1]); \
      values[2] = oetf (values[2]); \
    } \
} \
CONVERT_FUNC (name)

#define TRANSFORM_PAIR(name, func1, func2) \
static inline void \
name (SitColorState *self, \
      float          values[4]) \
{ \
  func1 (self, values); \
  func2 (self, values); \
} \
CONVERT_FUNC (name)

TRANSFORM(srgb_to_srgb_linear,           srgb_eotf, IDENTITY,        NONE, IDENTITY, NONE)
TRANSFORM(srgb_linear_to_srgb,           NONE,      IDENTITY,        NONE, IDENTITY, srgb_oetf)
TRANSFORM(rec2100_pq_to_rec2100_linear,  pq_eotf,   IDENTITY,        NONE, IDENTITY, NONE)
TRANSFORM(rec2100_linear_to_rec2100_pq,  NONE,      IDENTITY,        NONE, IDENTITY, pq_oetf)
TRANSFORM(srgb_linear_to_rec2100_linear, NONE,      srgb_to_rec2020, NONE, IDENTITY, NONE)
TRANSFORM(rec2100_linear_to_srgb_linear, NONE,      rec2020_to_srgb, NONE, IDENTITY, NONE)
TRANSFORM(srgb_to_rec2100_linear,        srgb_eotf, srgb_to_rec2020, NONE, IDENTITY, NONE)
TRANSFORM(rec2100_pq_to_srgb_linear,     pq_eotf,   rec2020_to_srgb, NONE, IDENTITY, NONE)
TRANSFORM(srgb_linear_to_rec2100_pq,     NONE,      srgb_to_rec2020, NONE, IDENTITY, pq_oetf)
TRANSFORM(rec2100_linear_to_srgb,        NONE,      rec2020_to_srgb, NONE, IDENTITY, srgb_oetf)
TRANSFORM(srgb_to_rec2100_pq,            srgb_eotf, srgb_to_rec2020, NONE, IDENTITY, pq_oetf)
TRANSFORM(rec2100_pq_to_srgb,            pq_eotf,   rec2020_to_srgb, NONE, IDENTITY, srgb_oetf)

TRANSFORM(oklab_to_srgb_linear,          NONE,      oklab_to_lms,    from_oklab_nl, lms_to_srgb,    NONE)
TRANSFORM(oklab_to_srgb,                 NONE,      oklab_to_lms,    from_oklab_nl, lms_to_srgb,    srgb_oetf)
TRANSFORM(oklab_to_rec2100_linear,       NONE,      oklab_to_lms,    from_oklab_nl, lms_to_rec2020, NONE)
TRANSFORM(oklab_to_rec2100_pq,           NONE,      oklab_to_lms,    from_oklab_nl, lms_to_rec2020, pq_oetf)
TRANSFORM(srgb_linear_to_oklab,          NONE,      srgb_to_lms,     to_oklab_nl,   lms_to_oklab,   NONE)
TRANSFORM(srgb_to_oklab,                 srgb_eotf, srgb_to_lms,     to_oklab_nl,   lms_to_oklab,   NONE)
TRANSFORM(rec2100_linear_to_oklab,       NONE,      rec2020_to_lms,  to_oklab_nl,   lms_to_oklab,   NONE)
TRANSFORM(rec2100_pq_to_oklab,           pq_eotf,   rec2020_to_lms,  to_oklab_nl,   lms_to_oklab,   NONE)

#define DEG_TO_RAD(x) ((x) * G_PI / 180)
#define RAD_TO_DEG(x) ((x) * 180 / G_PI)

static inline void
_sincosf (float  angle,
          float *out_s,
          float *out_c)
{
#ifdef HAVE_SINCOSF
  sincosf (angle, out_s, out_c);
#else
  *out_s = sinf (angle);
  *out_c = cosf (angle);
#endif
}

static void
oklch_to_oklab (SitColorState *self,
                float          values[4])
{
  float L, C, H, a, b;

  L = values[0];
  C = values[1];
  H = values[2];

  _sincosf (DEG_TO_RAD (H), &b, &a);
  a *= C;
  b *= C;

  values[0] = L;
  values[1] = a;
  values[2] = b;
}

static void
oklab_to_oklch (SitColorState *self,
                float          values[4])
{
  float L, a, b, C, H;

  L = values[0];
  a = values[1];
  b = values[2];

  C = hypotf (a, b);
  H = RAD_TO_DEG (atan2 (b, a));

  H = fmod (H, 360);
  if (H < 0)
    H += 360;

  values[0] = L;
  values[1] = C;
  values[2] = H;
}

TRANSFORM_PAIR (srgb_to_oklch,           srgb_to_oklab,           oklab_to_oklch)
TRANSFORM_PAIR (srgb_linear_to_oklch,    srgb_linear_to_oklab,    oklab_to_oklch)
TRANSFORM_PAIR (rec2100_pq_to_oklch,     rec2100_pq_to_oklab,     oklab_to_oklch)
TRANSFORM_PAIR (rec2100_linear_to_oklch, rec2100_linear_to_oklab, oklab_to_oklch)
TRANSFORM_PAIR (oklch_to_srgb,           oklch_to_oklab,          oklab_to_srgb)
TRANSFORM_PAIR (oklch_to_srgb_linear,    oklch_to_oklab,          oklab_to_srgb_linear)
TRANSFORM_PAIR (oklch_to_rec2100_pq,     oklch_to_oklab,          oklab_to_rec2100_pq)
TRANSFORM_PAIR (oklch_to_rec2100_linear, oklch_to_oklab,          oklab_to_rec2100_linear)

/* }}} */
/* {{{ Default implementation */
/* {{{ Vfuncs */

static gboolean
sit_default_color_state_equal (SitColorState *self,
                               SitColorState *other)
{
  return self == other;
}

static const char *
sit_default_color_state_get_name (SitColorState *color_state)
{
  SitDefaultColorState *self = (SitDefaultColorState *) color_state;

  return self->name;
}

static SitColorState *
sit_default_color_state_get_no_srgb_tf (SitColorState *color_state)
{
  SitDefaultColorState *self = (SitDefaultColorState *) color_state;

  return self->no_srgb;
}

static SitFloatColorConvert
sit_default_color_state_get_convert_to (SitColorState  *color_state,
                                        SitColorState  *target)
{
  SitDefaultColorState *self = (SitDefaultColorState *) color_state;

  if (SIT_IS_DEFAULT_COLOR_STATE (target))
    return self->convert_to[SIT_DEFAULT_COLOR_STATE_ID (target)];

  return NULL;
}

static SitFloatColorConvert
sit_default_color_state_get_convert_from (SitColorState  *color_state,
                                          SitColorState  *source)
{
  /* This is ok because the default-to-default conversion functions
   * don't use the passed colorstate at all.
   */
  return sit_default_color_state_get_convert_to (source, color_state);
}

static const SitCicp *
sit_default_color_state_get_cicp (SitColorState *color_state)
{
  SitDefaultColorState *self = (SitDefaultColorState *) color_state;

  if (self->cicp.color_primaries == 0)
    return NULL;

  return &self->cicp;
}

/* }}} */

static const
SitColorStateClass SIT_DEFAULT_COLOR_STATE_CLASS = {
  .free = NULL, /* crash here if this ever happens */
  .equal = sit_default_color_state_equal,
  .get_name = sit_default_color_state_get_name,
  .get_no_srgb_tf = sit_default_color_state_get_no_srgb_tf,
  .get_convert_to = sit_default_color_state_get_convert_to,
  .get_convert_from = sit_default_color_state_get_convert_from,
  .get_cicp = sit_default_color_state_get_cicp,
};

SitDefaultColorState sit_default_color_states[] = {
  [SIT_COLOR_STATE_ID_SRGB] = {
    .parent = {
      .klass = &SIT_DEFAULT_COLOR_STATE_CLASS,
      .ref_count = 0,
      .depth = SIT_MEMORY_U8_SRGB,
      .hue_channel = SIT_COLOR_CHANNEL_ALPHA,
      .rendering_color_state = SIT_COLOR_STATE_SRGB,
      .rendering_color_state_linear = SIT_COLOR_STATE_SRGB_LINEAR,
    },
    .name = "srgb",
    .no_srgb = SIT_COLOR_STATE_SRGB_LINEAR,
    .convert_to = {
      [SIT_COLOR_STATE_ID_SRGB_LINEAR] = sit_convert_srgb_to_srgb_linear,
      [SIT_COLOR_STATE_ID_REC2100_PQ] = sit_convert_srgb_to_rec2100_pq,
      [SIT_COLOR_STATE_ID_REC2100_LINEAR] = sit_convert_srgb_to_rec2100_linear,
    },
    .cicp = { 1, 13, 0, 1 },
  },
  [SIT_COLOR_STATE_ID_SRGB_LINEAR] = {
    .parent = {
      .klass = &SIT_DEFAULT_COLOR_STATE_CLASS,
      .ref_count = 0,
      .depth = SIT_MEMORY_U8,
      .hue_channel = SIT_COLOR_CHANNEL_ALPHA,
      .rendering_color_state = SIT_COLOR_STATE_SRGB_LINEAR,
      .rendering_color_state_linear = SIT_COLOR_STATE_SRGB_LINEAR,
    },
    .name = "srgb-linear",
    .no_srgb = NULL,
    .convert_to = {
      [SIT_COLOR_STATE_ID_SRGB] = sit_convert_srgb_linear_to_srgb,
      [SIT_COLOR_STATE_ID_REC2100_PQ] = sit_convert_srgb_linear_to_rec2100_pq,
      [SIT_COLOR_STATE_ID_REC2100_LINEAR] = sit_convert_srgb_linear_to_rec2100_linear,
    },
    .cicp = { 1, 8, 0, 1 },
  },
  [SIT_COLOR_STATE_ID_REC2100_PQ] = {
    .parent = {
      .klass = &SIT_DEFAULT_COLOR_STATE_CLASS,
      .ref_count = 0,
      .depth = SIT_MEMORY_FLOAT16,
      .hue_channel = SIT_COLOR_CHANNEL_ALPHA,
      .rendering_color_state = SIT_COLOR_STATE_REC2100_PQ,
      .rendering_color_state_linear = SIT_COLOR_STATE_REC2100_LINEAR,
    },
    .name = "rec2100-pq",
    .no_srgb = NULL,
    .convert_to = {
      [SIT_COLOR_STATE_ID_SRGB] = sit_convert_rec2100_pq_to_srgb,
      [SIT_COLOR_STATE_ID_SRGB_LINEAR] = sit_convert_rec2100_pq_to_srgb_linear,
      [SIT_COLOR_STATE_ID_REC2100_LINEAR] = sit_convert_rec2100_pq_to_rec2100_linear,
    },
    .cicp = { 9, 16, 0, 1 },
  },
  [SIT_COLOR_STATE_ID_REC2100_LINEAR] = {
    .parent = {
      .klass = &SIT_DEFAULT_COLOR_STATE_CLASS,
      .ref_count = 0,
      .depth = SIT_MEMORY_FLOAT16,
      .hue_channel = SIT_COLOR_CHANNEL_ALPHA,
      .rendering_color_state = SIT_COLOR_STATE_REC2100_LINEAR,
      .rendering_color_state_linear = SIT_COLOR_STATE_REC2100_LINEAR,
    },
    .name = "rec2100-linear",
    .no_srgb = NULL,
    .convert_to = {
      [SIT_COLOR_STATE_ID_SRGB] = sit_convert_rec2100_linear_to_srgb,
      [SIT_COLOR_STATE_ID_SRGB_LINEAR] = sit_convert_rec2100_linear_to_srgb_linear,
      [SIT_COLOR_STATE_ID_REC2100_PQ] = sit_convert_rec2100_linear_to_rec2100_pq,
    },
    .cicp = { 9, 8, 0, 1 },
  },
};

G_STATIC_ASSERT (G_N_ELEMENTS (sit_default_color_states) == SIT_COLOR_STATE_N_IDS);

static gboolean
sit_builtin_color_state_equal (SitColorState *self,
                               SitColorState *other)
{
  return self == other;
}

static const char *
sit_builtin_color_state_get_name (SitColorState *color_state)
{
  SitBuiltinColorState *self = (SitBuiltinColorState *) color_state;

  return self->name;
}

/*<private>
 * sit_color_state_get_hue_channel:
 * @self: the color state
 * @out_channel: (out caller-allocates): the channel
 *
 * Checks if the color state has a hue channel and returns it if
 * there is one.
 * 
 * Unlike other channels, hue channels are periodic, so they may
 * need different treatment in various places.
 *
 * Returns: true if the color state has a hue channel
 **/
gboolean
sit_color_state_get_hue_channel (SitColorState   *self,
                                 SitColorChannel *out_channel)
{
  if (self->hue_channel == SIT_COLOR_CHANNEL_ALPHA)
    return FALSE;

  *out_channel = self->hue_channel;
  return TRUE;
}

static SitColorState *
sit_builtin_color_state_get_no_srgb_tf (SitColorState *color_state)
{
  return NULL;
}

static SitFloatColorConvert
sit_builtin_color_state_get_convert_to (SitColorState  *color_state,
                                        SitColorState  *target)
{
  SitBuiltinColorState *self = (SitBuiltinColorState *) color_state;

  if (SIT_IS_DEFAULT_COLOR_STATE (target))
    return self->convert_to[SIT_DEFAULT_COLOR_STATE_ID (target)];

  return NULL;
}

static SitFloatColorConvert
sit_builtin_color_state_get_convert_from (SitColorState  *color_state,
                                          SitColorState  *source)
{
  SitBuiltinColorState *self = (SitBuiltinColorState *) color_state;

  if (SIT_IS_DEFAULT_COLOR_STATE (source))
    return self->convert_from[SIT_DEFAULT_COLOR_STATE_ID (source)];

  return NULL;
}

static const SitCicp *
sit_builtin_color_state_get_cicp (SitColorState *color_state)
{
  return NULL;
}

/* }}} */

static const
SitColorStateClass SIT_BUILTIN_COLOR_STATE_CLASS = {
  .free = NULL, /* crash here if this ever happens */
  .equal = sit_builtin_color_state_equal,
  .get_name = sit_builtin_color_state_get_name,
  .get_no_srgb_tf = sit_builtin_color_state_get_no_srgb_tf,
  .get_convert_to = sit_builtin_color_state_get_convert_to,
  .get_convert_from = sit_builtin_color_state_get_convert_from,
  .get_cicp = sit_builtin_color_state_get_cicp,
};

SitBuiltinColorState sit_builtin_color_states[] = {
  [SIT_BUILTIN_COLOR_STATE_ID_OKLAB] = {
    .parent = {
      .klass = &SIT_BUILTIN_COLOR_STATE_CLASS,
      .ref_count = 0,
      .depth = SIT_MEMORY_FLOAT16,
      .hue_channel = SIT_COLOR_CHANNEL_ALPHA,
      .rendering_color_state = SIT_COLOR_STATE_SRGB,
    },
    .name = "oklab",
    .convert_to = {
      [SIT_COLOR_STATE_ID_SRGB] = sit_convert_oklab_to_srgb,
      [SIT_COLOR_STATE_ID_SRGB_LINEAR] = sit_convert_oklab_to_srgb_linear,
      [SIT_COLOR_STATE_ID_REC2100_PQ] = sit_convert_oklab_to_rec2100_pq,
      [SIT_COLOR_STATE_ID_REC2100_LINEAR] = sit_convert_oklab_to_rec2100_linear,
    },
    .convert_from = {
      [SIT_COLOR_STATE_ID_SRGB] = sit_convert_srgb_to_oklab,
      [SIT_COLOR_STATE_ID_SRGB_LINEAR] = sit_convert_srgb_linear_to_oklab,
      [SIT_COLOR_STATE_ID_REC2100_PQ] = sit_convert_rec2100_pq_to_oklab,
      [SIT_COLOR_STATE_ID_REC2100_LINEAR] = sit_convert_rec2100_linear_to_oklab,
    },
  },
  [SIT_BUILTIN_COLOR_STATE_ID_OKLCH] = {
    .parent = {
      .klass = &SIT_BUILTIN_COLOR_STATE_CLASS,
      .ref_count = 0,
      .depth = SIT_MEMORY_FLOAT16,
      .hue_channel = SIT_COLOR_CHANNEL_BLUE,
      .rendering_color_state = SIT_COLOR_STATE_SRGB,
    },
    .name = "oklch",
    .convert_to = {
      [SIT_COLOR_STATE_ID_SRGB] = sit_convert_oklch_to_srgb,
      [SIT_COLOR_STATE_ID_SRGB_LINEAR] = sit_convert_oklch_to_srgb_linear,
      [SIT_COLOR_STATE_ID_REC2100_PQ] = sit_convert_oklch_to_rec2100_pq,
      [SIT_COLOR_STATE_ID_REC2100_LINEAR] = sit_convert_oklch_to_rec2100_linear,
    },
    .convert_from = {
      [SIT_COLOR_STATE_ID_SRGB] = sit_convert_srgb_to_oklch,
      [SIT_COLOR_STATE_ID_SRGB_LINEAR] = sit_convert_srgb_linear_to_oklch,
      [SIT_COLOR_STATE_ID_REC2100_PQ] = sit_convert_rec2100_pq_to_oklch,
      [SIT_COLOR_STATE_ID_REC2100_LINEAR] = sit_convert_rec2100_linear_to_oklch,
    },
  },
};

/* }}} */
/* {{{ Cicp implementation */

typedef struct _SitCicpColorState SitCicpColorState;
struct _SitCicpColorState
{
  SitColorState parent;

  SitColorState *no_srgb;

  char *name;

  SitTransferFunc eotf;
  SitTransferFunc oetf;

  float to_srgb[9];
  float to_rec2020[9];
  float from_srgb[9];
  float from_rec2020[9];

  const float *from_yuv;
  const float *to_yuv;

  SitCicp cicp;
};

/* {{{ Conversion functions */

#define TRANSFORM_FROM_CICP(name, matrix, oetf) \
static void \
name (SitColorState  *color_state, \
      float         (*values)[4], \
      gsize           n_values) \
{ \
  SitCicpColorState *self = (SitCicpColorState *) color_state; \
\
  transform_from_cicp (self, oetf, self->matrix, values, n_values); \
}

static void
transform_from_cicp (SitCicpColorState *self,
                     SitTransferFunc    oetf,
                     float              matrix[9],
                     float            (*values)[4],
                     gsize              n_values)
{
  for (gsize i = 0; i < n_values; i++)
    {
      if (self->cicp.range == SIT_CICP_RANGE_NARROW)
        {
          values[i][0] = CLAMP ((values[i][0] - 16.0/255.0) * 255.0 / 224.0, 0.0, 1.0);
          values[i][1] = CLAMP ((values[i][1] - 16.0/255.0) * 255.0 / 219.0, 0.0, 1.0);
          values[i][2] = CLAMP ((values[i][2] - 16.0/255.0) * 255.0 / 224.0, 0.0, 1.0);
        }
      if (self->from_yuv)
        {
          float res[3];
          values[i][0] -= 0.5;
          values[i][2] -= 0.5;
          res[0] = self->from_yuv[0] * values[i][0] + self->from_yuv[1] * values[i][1] + self->from_yuv[2] * values[i][2];
          res[1] = self->from_yuv[3] * values[i][0] + self->from_yuv[4] * values[i][1] + self->from_yuv[5] * values[i][2];
          res[2] = self->from_yuv[6] * values[i][0] + self->from_yuv[7] * values[i][1] + self->from_yuv[8] * values[i][2];
          values[i][0] = res[0];
          values[i][1] = res[1];
          values[i][2] = res[2];
        }
      if (self->eotf != NONE)
        {
          values[i][0] = self->eotf (values[i][0]);
          values[i][1] = self->eotf (values[i][1]);
          values[i][2] = self->eotf (values[i][2]);
        }
      if (matrix != IDENTITY)
        {
          float res[3];
          res[0] = matrix[0] * values[i][0] + matrix[1] * values[i][1] + matrix[2] * values[i][2];
          res[1] = matrix[3] * values[i][0] + matrix[4] * values[i][1] + matrix[5] * values[i][2];
          res[2] = matrix[6] * values[i][0] + matrix[7] * values[i][1] + matrix[8] * values[i][2];
          values[i][0] = res[0];
          values[i][1] = res[1];
          values[i][2] = res[2];
        }
      if (oetf != NONE)
        {
          values[i][0] = oetf (values[i][0]);
          values[i][1] = oetf (values[i][1]);
          values[i][2] = oetf (values[i][2]);
        }
    }
}

#define TRANSFORM_TO_CICP(name, eotf, matrix) \
static void \
name (SitColorState  *color_state, \
      float         (*values)[4], \
      gsize           n_values) \
{ \
  SitCicpColorState *self = (SitCicpColorState *) color_state; \
\
  transform_to_cicp (self, eotf, self->matrix, values, n_values); \
}

static void
transform_to_cicp (SitCicpColorState *self,
                   SitTransferFunc    eotf,
                   float              matrix[9],
                   float            (*values)[4],
                   gsize              n_values)
{
  for (gsize i = 0; i < n_values; i++)
    {
      if (eotf != NONE)
        {
          values[i][0] = eotf (values[i][0]);
          values[i][1] = eotf (values[i][1]);
          values[i][2] = eotf (values[i][2]);
        }
      if (matrix != IDENTITY)
        {
          float res[3];
          res[0] = matrix[0] * values[i][0] + matrix[1] * values[i][1] + matrix[2] * values[i][2];
          res[1] = matrix[3] * values[i][0] + matrix[4] * values[i][1] + matrix[5] * values[i][2];
          res[2] = matrix[6] * values[i][0] + matrix[7] * values[i][1] + matrix[8] * values[i][2];
          values[i][0] = res[0];
          values[i][1] = res[1];
          values[i][2] = res[2];
        }
      else
        {
          float tmp = values[i][2];
          values[i][2] = values[i][0];
          values[i][0] = values[i][1];
          values[i][1] = tmp;
        }
      if (self->oetf != NONE)
        {
          values[i][0] = self->oetf (values[i][0]);
          values[i][1] = self->oetf (values[i][1]);
          values[i][2] = self->oetf (values[i][2]);
        }
      if (self->to_yuv)
        {
          float res[3];
          res[0] = self->to_yuv[0] * values[i][0] + self->to_yuv[1] * values[i][1] + self->to_yuv[2] * values[i][2];
          res[1] = self->to_yuv[3] * values[i][0] + self->to_yuv[4] * values[i][1] + self->to_yuv[5] * values[i][2];
          res[2] = self->to_yuv[6] * values[i][0] + self->to_yuv[7] * values[i][1] + self->to_yuv[8] * values[i][2];
          values[i][0] = res[0] + 0.5;
          values[i][1] = res[1];
          values[i][2] = res[2] + 0.5;
        }
      values[i][0] = CLAMP (values[i][0], 0.0, 1.0);
      values[i][1] = CLAMP (values[i][1], 0.0, 1.0);
      values[i][2] = CLAMP (values[i][2], 0.0, 1.0);
      if (self->cicp.range == SIT_CICP_RANGE_NARROW)
        {
          values[i][0] = values[i][0] * 224.0 / 255.0 + 16.0 / 255.0;
          values[i][1] = values[i][1] * 219.0 / 255.0 + 16.0 / 255.0;
          values[i][2] = values[i][2] * 224.0 / 255.0 + 16.0 / 255.0;
        }
    }
}

TRANSFORM_FROM_CICP(sit_convert_cicp_to_srgb,           to_srgb,      srgb_oetf)
TRANSFORM_FROM_CICP(sit_convert_cicp_to_srgb_linear,    to_srgb,      NONE)
TRANSFORM_FROM_CICP(sit_convert_cicp_to_rec2100_pq,     to_rec2020,   pq_oetf)
TRANSFORM_FROM_CICP(sit_convert_cicp_to_rec2100_linear, to_rec2020,   NONE)

TRANSFORM_TO_CICP(sit_convert_cicp_from_srgb,           srgb_eotf,   from_srgb)
TRANSFORM_TO_CICP(sit_convert_cicp_from_srgb_linear,    NONE,        from_srgb)
TRANSFORM_TO_CICP(sit_convert_cicp_from_rec2100_pq,     pq_eotf,     from_rec2020)
TRANSFORM_TO_CICP(sit_convert_cicp_from_rec2100_linear, NONE,        from_rec2020)

/* }}} */
/* {{{ Vfuncs */

static void
sit_cicp_color_state_free (SitColorState *cs)
{
  SitCicpColorState *self = (SitCicpColorState *) cs;

  g_free (self->name);

  if (self->no_srgb)
    sit_color_state_unref (self->no_srgb);

  g_free (self);
}

static gboolean
sit_cicp_color_state_equal (SitColorState *self,
                            SitColorState *other)
{
  SitCicpColorState *cs1 = (SitCicpColorState *) self;
  SitCicpColorState *cs2 = (SitCicpColorState *) other;

  return sit_cicp_equal (&cs1->cicp, &cs2->cicp);
}

static const char *
sit_cicp_color_state_get_name (SitColorState *self)
{
  SitCicpColorState *cs = (SitCicpColorState *) self;

  return cs->name;
}

static SitColorState *
sit_cicp_color_state_get_no_srgb_tf (SitColorState *self)
{
  SitCicpColorState *cs = (SitCicpColorState *) self;

  return cs->no_srgb;
}

static SitFloatColorConvert
sit_cicp_color_state_get_convert_to (SitColorState *self,
                                     SitColorState *target)
{
  if (!SIT_IS_DEFAULT_COLOR_STATE (target))
    return NULL;

  switch (SIT_DEFAULT_COLOR_STATE_ID (target))
    {
    case SIT_COLOR_STATE_ID_SRGB:
      return sit_convert_cicp_to_srgb;
    case SIT_COLOR_STATE_ID_SRGB_LINEAR:
      return sit_convert_cicp_to_srgb_linear;
    case SIT_COLOR_STATE_ID_REC2100_PQ:
      return sit_convert_cicp_to_rec2100_pq;
    case SIT_COLOR_STATE_ID_REC2100_LINEAR:
      return sit_convert_cicp_to_rec2100_linear;

    case SIT_COLOR_STATE_N_IDS:
    default:
      g_assert_not_reached ();
    }

  return NULL;
}

static SitFloatColorConvert
sit_cicp_color_state_get_convert_from (SitColorState *self,
                                       SitColorState *source)
{
  if (!SIT_IS_DEFAULT_COLOR_STATE (source))
    return NULL;

  switch (SIT_DEFAULT_COLOR_STATE_ID (source))
    {
    case SIT_COLOR_STATE_ID_SRGB:
      return sit_convert_cicp_from_srgb;
    case SIT_COLOR_STATE_ID_SRGB_LINEAR:
      return sit_convert_cicp_from_srgb_linear;
    case SIT_COLOR_STATE_ID_REC2100_PQ:
      return sit_convert_cicp_from_rec2100_pq;
    case SIT_COLOR_STATE_ID_REC2100_LINEAR:
      return sit_convert_cicp_from_rec2100_linear;

    case SIT_COLOR_STATE_N_IDS:
    default:
      g_assert_not_reached ();
    }

  return NULL;
}

static const SitCicp *
sit_cicp_color_state_get_cicp (SitColorState  *color_state)
{
  SitCicpColorState *self = (SitCicpColorState *) color_state;

  return &self->cicp;
}

/* }}} */

static const
SitColorStateClass SIT_CICP_COLOR_STATE_CLASS = {
  .free = sit_cicp_color_state_free,
  .equal = sit_cicp_color_state_equal,
  .get_name = sit_cicp_color_state_get_name,
  .get_no_srgb_tf = sit_cicp_color_state_get_no_srgb_tf,
  .get_convert_to = sit_cicp_color_state_get_convert_to,
  .get_convert_from = sit_cicp_color_state_get_convert_from,
  .get_cicp = sit_cicp_color_state_get_cicp,
};

static inline float *
multiply (float       res[9],
          const float m1[9],
          const float m2[9])
{
#define IDX(i,j) 3*i+j
  for (int i = 0; i < 3; i++)
    for (int j = 0; j < 3; j++)
      res[IDX(i,j)] =   m1[IDX(i,0)] * m2[IDX(0,j)]
                      + m1[IDX(i,1)] * m2[IDX(1,j)]
                      + m1[IDX(i,2)] * m2[IDX(2,j)];

  return res;
}

SitColorState *
sit_color_state_new_for_cicp (const SitCicp  *cicp,
                              GError        **error)
{
  SitCicpColorState *self;
  SitTransferFunc eotf;
  SitTransferFunc oetf;
  gconstpointer to_xyz;
  gconstpointer from_xyz;
  gconstpointer to_yuv = NULL;
  gconstpointer from_yuv = NULL;

  if (cicp->color_primaries == 2 ||
      cicp->transfer_function == 2 ||
      cicp->matrix_coefficients == 2)
    {
      g_set_error (error,
                   G_IO_ERROR, G_IO_ERROR_FAILED,
                   _("cicp: Unspecified parameters not supported"));
      return NULL;
    }

  for (guint i = 0; i < SIT_COLOR_STATE_N_IDS; i++)
    {
      if (sit_cicp_equal (cicp, &sit_default_color_states[i].cicp))
        return (SitColorState *) &sit_default_color_states[i];
    }

  switch (cicp->transfer_function)
    {
    case 1:
    case 6:
    case 14:
    case 15:
      eotf = bt709_eotf;
      oetf = bt709_oetf;
      break;
    case 4:
      eotf = gamma22_eotf;
      oetf = gamma22_oetf;
      break;
    case 5:
      eotf = gamma28_eotf;
      oetf = gamma28_oetf;
      break;
    case 8:
      eotf = NONE;
      oetf = NONE;
      break;
    case 13:
      eotf = srgb_eotf;
      oetf = srgb_oetf;
      break;
    case 16:
      eotf = pq_eotf;
      oetf = pq_oetf;
      break;
    case 18:
      eotf = hlg_eotf;
      oetf = hlg_oetf;
      break;
    default:
      g_set_error (error,
                   G_IO_ERROR, G_IO_ERROR_FAILED,
                   _("cicp: Transfer function %u not supported"),
                   cicp->transfer_function);
      return NULL;
    }

  switch (cicp->color_primaries)
    {
    case 1:
      to_xyz = srgb_to_xyz;
      from_xyz = xyz_to_srgb;
      break;
    case 5:
      to_xyz = pal_to_xyz;
      from_xyz = xyz_to_pal;
      break;
    case 6:
    case 7:
      to_xyz = ntsc_to_xyz;
      from_xyz = xyz_to_ntsc;
      break;
    case 9:
      to_xyz = rec2020_to_xyz;
      from_xyz = xyz_to_rec2020;
      break;
    case 12:
      to_xyz = p3_to_xyz;
      from_xyz = xyz_to_p3;
      break;
    default:
      g_set_error (error,
                   G_IO_ERROR, G_IO_ERROR_FAILED,
                   _("cicp: Color primaries %u not supported"),
                   cicp->color_primaries);
      return NULL;
    }

  switch (cicp->matrix_coefficients)
    {
    case 0:
      to_yuv = IDENTITY;
      from_yuv = IDENTITY;
      break;
    case 1:
      to_yuv = rgb_to_bt709;
      from_yuv = bt709_to_rgb;
      break;
    case 5:
    case 6:
      to_yuv = rgb_to_bt601;
      from_yuv = bt601_to_rgb;
      break;
    case 9:
      to_yuv = rgb_to_bt2020;
      from_yuv = bt2020_to_rgb;
      break;
    default:
      g_set_error (error,
                   G_IO_ERROR, G_IO_ERROR_FAILED,
                   _("cicp: Matrix coefficients %u, %s not supported"),
                   cicp->matrix_coefficients,
                   cicp->range == SIT_CICP_RANGE_NARROW ? "narrow" : "full");
      return NULL;
    }

  self = g_new0 (SitCicpColorState, 1);

  self->parent.klass = &SIT_CICP_COLOR_STATE_CLASS;
  self->parent.ref_count = 1;

  /* sRGB is special-cased by being a default colorstate */
  self->parent.rendering_color_state = SIT_COLOR_STATE_REC2100_PQ;
  self->parent.rendering_color_state_linear = SIT_COLOR_STATE_REC2100_LINEAR;

  self->parent.depth = SIT_MEMORY_FLOAT16;
  self->parent.hue_channel = SIT_COLOR_CHANNEL_ALPHA;

  memcpy (&self->cicp, cicp, sizeof (SitCicp));

  self->to_yuv = to_yuv;
  self->from_yuv = from_yuv;

  self->eotf = eotf;
  self->oetf = oetf;

  multiply (self->to_srgb, xyz_to_srgb, to_xyz);
  multiply (self->to_rec2020, xyz_to_rec2020, to_xyz);
  multiply (self->from_srgb, from_xyz, srgb_to_xyz);
  multiply (self->from_rec2020, from_xyz, rec2020_to_xyz);

  self->name = g_strdup_printf ("cicp-%u/%u/%u/%u",
                                cicp->color_primaries,
                                cicp->transfer_function,
                                cicp->matrix_coefficients,
                                cicp->range);

  if (cicp->transfer_function == 13)
    {
      self->no_srgb = sit_color_state_new_for_cicp (&(SitCicp) {
                                                      cicp->color_primaries,
                                                      8,
                                                      cicp->matrix_coefficients,
                                                      cicp->range },
                                                    NULL);
    }

  return (SitColorState *) self;
}

/* }}} */
/* {{{ Private API */

/*<private>
 * sit_color_state_get_name:
 * @self: a colorstate
 *
 * Returns the name of @self.
 *
 * This is *not* a translated, user-visible string.
 *
 * Returns: (transfer none): a name for representing the color state
 *     in diagnostic output
 */
const char *
sit_color_state_get_name (SitColorState *self)
{
  return self->klass->get_name (self);
}

/*<private>
 * sit_color_state_get_no_srgb_tf:
 * @self: a colorstate
 *
 * This function checks if the colorstate uses an sRGB transfer function
 * as final operation. In that case, it is suitable for use with GL_SRGB
 * (and the Vulkan equivalents).
 *
 * If it is suitable, the colorstate without the transfer function is
 * returned. Otherwise, this function returns NULL.
 *
 * Returns: (transfer none): the colorstate without sRGB transfer function.
 **/
SitColorState *
sit_color_state_get_no_srgb_tf (SitColorState *self)
{
  if (!SIT_DISPLAY_NOTE_ENABLED (LINEAR))
    return FALSE;

  return self->klass->get_no_srgb_tf (self);
}

SitColorState *
sit_color_state_yuv (void)
{
  static SitColorState *yuv_cs;

  if (g_once_init_enter_pointer (&yuv_cs))
    {
      SitColorState *cs;

      cs = sit_color_state_new_for_cicp (&(SitCicp) { 1, 13, 5, 0 }, NULL);
      g_assert (cs);

      g_once_init_leave_pointer (&yuv_cs, cs);
    }

  return yuv_cs;
}

/* }}} */

/* vim:set foldmethod=marker: */
