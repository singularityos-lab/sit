#pragma once

#include "sitrendernode.h"
#include <cairo.h>

#include "sit/display/sitmemoryformatprivate.h"
#include "sit/display/sitcolorprivate.h"

G_BEGIN_DECLS

/*< private >
 * SitGradientStop:
 * @offset: the offset of the color stop, as a value between 0 and 1
 * @transition_hint: where to place the midpoint between the previous stop
 *   and this one, as a value between 0 and 1. If this is != 0.5, the
 *   interpolation is non-linear
 * @color: the color at the given offset
 *
 * A color stop in a gradient node.
 */
typedef struct _SitGradientStop SitGradientStop;
struct _SitGradientStop
{
  float offset;
  float transition_hint;
  SitColor color;
};

typedef enum
{
  SIT_HUE_INTERPOLATION_SHORTER,
  SIT_HUE_INTERPOLATION_LONGER,
  SIT_HUE_INTERPOLATION_INCREASING,
  SIT_HUE_INTERPOLATION_DECREASING,
} SitHueInterpolation;

typedef enum
{
  SIT_REPEAT_NONE,
  SIT_REPEAT_PAD,
  SIT_REPEAT_REPEAT,
  SIT_REPEAT_REFLECT,
} SitRepeat;

typedef struct _SitGradient SitGradient;

static inline void
clear_stop (SitGradientStop *s)
{
  sit_color_finish (&s->color);
}

#define SIT_ARRAY_NAME gradient_stops
#define SIT_ARRAY_TYPE_NAME GradientStops
#define SIT_ARRAY_ELEMENT_TYPE SitGradientStop
#define SIT_ARRAY_BY_VALUE 1
#define SIT_ARRAY_PREALLOC 4
#define SIT_ARRAY_NO_MEMSET 1
#define SIT_ARRAY_FREE_FUNC clear_stop
#include "sit/display/sitarrayimpl.c"

struct _SitGradient
{
  GradientStops stops;
  SitColorState *interpolation;
  SitHueInterpolation hue_interpolation;
  gboolean premultiplied;
  SitRepeat repeat;
  gboolean opaque;
  SitColorStop *rgba_stops;
};

SitGradient *   sit_gradient_new                        (void);

SitGradient *   sit_gradient_copy                       (const SitGradient       *gradient);
void            sit_gradient_free                       (SitGradient             *gradient);

void            sit_gradient_clear                      (SitGradient             *gradient);
SitGradient *   sit_gradient_init_copy                  (SitGradient             *gradient,
                                                         const SitGradient       *orig);

gboolean        sit_gradient_equal                      (const SitGradient       *gradient0,
                                                         const SitGradient       *gradient1);

void            sit_gradient_add_stop                   (SitGradient             *gradient,
                                                         float                    offset,
                                                         float                    transition_hint,
                                                         const SitColor          *color);
void            sit_gradient_add_color_stops            (SitGradient             *gradient,
                                                         const SitColorStop      *stops,
                                                         gsize                    n_stops);
void            sit_gradient_set_repeat                 (SitGradient             *gradient,
                                                         SitRepeat                start);
void            sit_gradient_set_interpolation          (SitGradient             *gradient,
                                                         SitColorState           *interpolation);
void            sit_gradient_set_hue_interpolation      (SitGradient             *gradient,
                                                         SitHueInterpolation      hue_interpolation);
void            sit_gradient_set_premultiplied          (SitGradient             *gradient,
                                                         gboolean                 premultiplied);

gsize           sit_gradient_get_n_stops                (const SitGradient       *gradient);
const SitGradientStop *
                sit_gradient_get_stops                  (const SitGradient       *gradient);
const SitColor *sit_gradient_get_stop_color             (const SitGradient       *gradient,
                                                         gsize                    idx);
float           sit_gradient_get_stop_offset            (const SitGradient       *gradient,
                                                         gsize                    idx);
float           sit_gradient_get_stop_transition_hint   (const SitGradient       *gradient,
                                                         gsize                    idx);

SitColorState * sit_gradient_get_interpolation          (const SitGradient       *gradient);
SitHueInterpolation
                sit_gradient_get_hue_interpolation      (const SitGradient       *gradient);
gboolean        sit_gradient_get_premultiplied          (const SitGradient       *gradient);
SitRepeat       sit_gradient_get_repeat                 (const SitGradient       *gradient);
gboolean        sit_gradient_is_opaque                  (const SitGradient       *gradient);
const SitColor *sit_gradient_check_single_color         (const SitGradient       *gradient);
void            sit_gradient_get_average_color          (const SitGradient       *self,
                                                         SitColor                *out_color);
const SitColorStop *
                sit_gradient_get_color_stops            (SitGradient             *gradient,
                                                         gsize                   *n_stops);

float           sit_hue_interpolation_fixup             (SitHueInterpolation      interp,
                                                         float                    h1,
                                                         float                    h2);
cairo_extend_t  sit_repeat_to_cairo (SitRepeat repeat);

G_END_DECLS
