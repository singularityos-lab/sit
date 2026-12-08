#pragma once

#include "sitcolorstate.h"

#include "sitcicpparamsprivate.h"
#include "sitdisplaydebugprivate.h"
#include "sitmemoryformatprivate.h"
#include "sitrgba.h"

typedef enum
{
  SIT_COLOR_STATE_ID_SRGB,
  SIT_COLOR_STATE_ID_SRGB_LINEAR,
  SIT_COLOR_STATE_ID_REC2100_PQ,
  SIT_COLOR_STATE_ID_REC2100_LINEAR,

  SIT_COLOR_STATE_N_IDS
} SitColorStateId;

typedef enum
{
  SIT_BUILTIN_COLOR_STATE_ID_OKLAB,
  SIT_BUILTIN_COLOR_STATE_ID_OKLCH,

  SIT_BUILTIN_COLOR_STATE_N_IDS
} SitBuiltinColorStateId;

typedef struct _SitColorStateClass SitColorStateClass;

struct _SitColorState
{
  const SitColorStateClass *klass;
  gatomicrefcount ref_count;

  SitMemoryDepth depth;
  SitColorChannel hue_channel; /* use ALPHA for none */
  SitColorState *rendering_color_state;
  SitColorState *rendering_color_state_linear;
};

/* Note: self may be the source or the target colorstate */
typedef void            (* SitFloatColorConvert)(SitColorState  *self,
                                                 float         (*values)[4],
                                                 gsize           n_values);

struct _SitColorStateClass
{
  void                  (* free)                (SitColorState  *self);
  gboolean              (* equal)               (SitColorState  *self,
                                                 SitColorState  *other);
  const char *          (* get_name)            (SitColorState  *self);
  SitColorState *       (* get_no_srgb_tf)      (SitColorState  *self);
  SitFloatColorConvert  (* get_convert_to)      (SitColorState  *self,
                                                 SitColorState  *target);
  SitFloatColorConvert  (* get_convert_from)    (SitColorState  *self,
                                                 SitColorState  *source);
  const SitCicp *       (* get_cicp)            (SitColorState  *self);
};

typedef struct _SitDefaultColorState SitDefaultColorState;

struct _SitDefaultColorState
{
  SitColorState parent;

  const char *name;
  SitColorState *no_srgb;
  SitFloatColorConvert convert_to[SIT_COLOR_STATE_N_IDS];

  SitCicp cicp;
};

typedef struct _SitBuiltinColorState SitBuiltinColorState;

struct _SitBuiltinColorState
{
  SitColorState parent;

  const char *name;
  SitFloatColorConvert convert_to[SIT_COLOR_STATE_N_IDS];
  SitFloatColorConvert convert_from[SIT_COLOR_STATE_N_IDS];
};

extern SitDefaultColorState sit_default_color_states[SIT_COLOR_STATE_N_IDS];
extern SitBuiltinColorState sit_builtin_color_states[SIT_BUILTIN_COLOR_STATE_N_IDS];

#define SIT_COLOR_STATE_SRGB           ((SitColorState *) &sit_default_color_states[SIT_COLOR_STATE_ID_SRGB])
#define SIT_COLOR_STATE_SRGB_LINEAR    ((SitColorState *) &sit_default_color_states[SIT_COLOR_STATE_ID_SRGB_LINEAR])
#define SIT_COLOR_STATE_REC2100_PQ     ((SitColorState *) &sit_default_color_states[SIT_COLOR_STATE_ID_REC2100_PQ])
#define SIT_COLOR_STATE_REC2100_LINEAR ((SitColorState *) &sit_default_color_states[SIT_COLOR_STATE_ID_REC2100_LINEAR])
#define SIT_COLOR_STATE_OKLAB          ((SitColorState *) &sit_builtin_color_states[SIT_BUILTIN_COLOR_STATE_ID_OKLAB])
#define SIT_COLOR_STATE_OKLCH          ((SitColorState *) &sit_builtin_color_states[SIT_BUILTIN_COLOR_STATE_ID_OKLCH])
#define SIT_COLOR_STATE_YUV            (sit_color_state_yuv ())

#define SIT_IS_DEFAULT_COLOR_STATE(c) ((SitDefaultColorState *) (c) >= &sit_default_color_states[0] && \
                                       (SitDefaultColorState *) (c) < &sit_default_color_states[SIT_COLOR_STATE_N_IDS])
#define SIT_DEFAULT_COLOR_STATE_ID(c) ((SitColorStateId) (((SitDefaultColorState *) c) - sit_default_color_states))
#define SIT_IS_BUILTIN_COLOR_STATE(c) ((SitBuiltinColorState *) (c) >= &sit_builtin_color_states[0] && \
                                       (SitBuiltinColorState *) (c) < &sit_builtin_color_states[SIT_BUILTIN_COLOR_STATE_N_IDS])
#define SIT_BUILTIN_COLOR_STATE_ID(c) ((SitBuiltinColorStateId) (((SitBuiltinColorState *) c) - sit_builtin_color_states))

SitColorState * sit_color_state_yuv                     (void);
const char *    sit_color_state_get_name                (SitColorState          *self);
gboolean        sit_color_state_get_hue_channel         (SitColorState          *self,
                                                         SitColorChannel        *out_channel);
SitColorState * sit_color_state_get_no_srgb_tf          (SitColorState          *self);

SitColorState * sit_color_state_new_for_cicp            (const SitCicp          *cicp,
                                                         GError                **error);

static inline SitColorState *
sit_color_state_get_rendering_color_state (SitColorState *self)
{
  if (SIT_DISPLAY_NOTE_ENABLED (HDR))
    self = SIT_COLOR_STATE_REC2100_PQ;

  if (!SIT_DISPLAY_NOTE_ENABLED (LINEAR))
    return self->rendering_color_state;

  return self->rendering_color_state_linear;
}

static inline SitMemoryDepth
sit_color_state_get_depth (SitColorState *self)
{
  if (!SIT_DISPLAY_NOTE_ENABLED (LINEAR) && self->depth == SIT_MEMORY_U8_SRGB)
    return SIT_MEMORY_U8;

  return self->depth;
}

static inline SitColorState *
sit_color_state_get_by_id (SitColorStateId id)
{
  return (SitColorState *) &sit_default_color_states[id];
}

#define sit_color_state_ref(self) _sit_color_state_ref (self)
static inline SitColorState *
_sit_color_state_ref (SitColorState *self)
{
  if (SIT_IS_DEFAULT_COLOR_STATE (self) ||
      SIT_IS_BUILTIN_COLOR_STATE (self))
    return self;

  g_atomic_ref_count_inc (&self->ref_count);

  return self;
}

#define sit_color_state_unref(self) _sit_color_state_unref (self)
static inline void
_sit_color_state_unref (SitColorState *self)
{
  if (SIT_IS_DEFAULT_COLOR_STATE (self) ||
      SIT_IS_BUILTIN_COLOR_STATE (self))
    return;

  if (g_atomic_ref_count_dec (&self->ref_count))
    self->klass->free (self);
}

#define sit_color_state_equal(a,b) _sit_color_state_equal ((a), (b))
static inline gboolean
_sit_color_state_equal (SitColorState *self,
                        SitColorState *other)
{
  if (self == other)
    return TRUE;

  if (self->klass != other->klass)
    return FALSE;

  return self->klass->equal (self, other);
}

#define sit_color_state_equivalent(a,b) _sit_color_state_equivalent ((a), (b))
static inline gboolean
_sit_color_state_equivalent (SitColorState *self,
                             SitColorState *other)
{
  const SitCicp *cicp1;
  const SitCicp *cicp2;

  if (self == other)
    return TRUE;

  cicp1 = self->klass->get_cicp (self);
  cicp2 = self->klass->get_cicp (other);

  return sit_cicp_equivalent (cicp1, cicp2);
}

/* Note: the functions returned from this expect the source
 * color state to be passed as self
 */
static inline SitFloatColorConvert
sit_color_state_get_convert_to (SitColorState *self,
                                SitColorState *target)
{
  return self->klass->get_convert_to (self, target);
}

/* Note: the functions returned from this expect the target
 * color state to be passed as self
 */
static inline SitFloatColorConvert
sit_color_state_get_convert_from (SitColorState *self,
                                  SitColorState *source)
{
  return self->klass->get_convert_from (self, source);
}

static inline const SitCicp *
sit_color_state_get_cicp (SitColorState *self)
{
  return self->klass->get_cicp (self);
}

static inline void
sit_color_state_convert_color (SitColorState *src_cs,
                               const float    src[4],
                               SitColorState *dest_cs,
                               float          dest[4])
{
  SitFloatColorConvert convert = NULL;
  SitFloatColorConvert convert2 = NULL;

  dest[0] = src[0];
  dest[1] = src[1];
  dest[2] = src[2];
  dest[3] = src[3];

  if (sit_color_state_equal (src_cs, dest_cs))
    return;

  convert = sit_color_state_get_convert_to (src_cs, dest_cs);

  if (!convert)
    convert2 = sit_color_state_get_convert_from (dest_cs, src_cs);

  if (!convert && !convert2)
    {
      SitColorState *connection = SIT_COLOR_STATE_REC2100_LINEAR;
      convert = sit_color_state_get_convert_to (src_cs, connection);
      convert2 = sit_color_state_get_convert_from (dest_cs, connection);
    }

  if (convert)
    convert (src_cs,  (float(*)[4]) dest, 1);

  if (convert2)
    convert2 (dest_cs, (float(*)[4]) dest, 1);
}

static inline void
sit_color_state_from_rgba (SitColorState *self,
                           const SitRGBA *rgba,
                           float          out_color[4])
{
  sit_color_state_convert_color (SIT_COLOR_STATE_SRGB,
                                 (const float *) rgba,
                                 self,
                                 out_color);
}

static inline gboolean
sit_color_state_is_hdr (SitColorState *color_state)
{
  SitColorState *rendering_cs;

  rendering_cs = sit_color_state_get_rendering_color_state (color_state);

  return rendering_cs != SIT_COLOR_STATE_SRGB &&
         rendering_cs != SIT_COLOR_STATE_SRGB_LINEAR;
}
