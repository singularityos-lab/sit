#pragma once

#include "sitcairoblurprivate.h"
#include "sitroundedrect.h"

gboolean sit_cairo_shadow_needs_blur (double radius);

void sit_cairo_shadow_draw (cairo_t              *cr,
                            SitColorState        *ccs,
                            gboolean              inset,
                            const SitRoundedRect *box,
                            const SitRoundedRect *clip_box,
                            float                 radius,
                            const SitColor       *color,
                            SitBlurFlags          blur_flags);

typedef enum {
  TOP,
  RIGHT,
  BOTTOM,
  LEFT
} SitShadowSide;

void sit_cairo_shadow_draw_corner (cairo_t               *cr,
                                   SitColorState         *ccs,
                                   gboolean               inset,
                                   const SitRoundedRect  *box,
                                   const SitRoundedRect  *clip_box,
                                   float                  radius,
                                   const SitColor        *color,
                                   SitRectCorner              corner,
                                   cairo_rectangle_int_t *drawn_rect);

void sit_cairo_shadow_draw_side (cairo_t               *cr,
                                 SitColorState         *ccs,
                                 gboolean               inset,
                                 const SitRoundedRect  *box,
                                 const SitRoundedRect  *clip_box,
                                 float                  radius,
                                 const SitColor        *color,
                                 SitShadowSide          side,
                                 cairo_rectangle_int_t *drawn_rect);
