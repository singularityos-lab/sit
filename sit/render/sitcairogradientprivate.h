#pragma once

#include "sitgradientprivate.h"
#include "sit/display/sitcolorstateprivate.h"
#include "sit/display/sitcolorprivate.h"


typedef void (* SitColorStopCallback) (float          offset,
                                       SitColorState *ccs,
                                       float          values[4],
                                       gpointer       data);
void
sit_cairo_interpolate_color_stops (SitColorState        *ccs,
                                   SitColorState        *interpolation,
                                   SitHueInterpolation   hue_interpolation,
                                   float                 offset1,
                                   const SitColor       *color1,
                                   float                 offset2,
                                   const SitColor       *color2,
                                   float                 transition_hint,
                                   SitColorStopCallback  callback,
                                   gpointer              data);
