#pragma once

#include <sit/display.h>

typedef struct _SitHSLA SitHSLA;

struct _SitHSLA {
  float hue;
  float saturation;
  float lightness;
  float alpha;
};

void            _sit_hsla_init_from_rgba    (SitHSLA          *hsla,
                                             const SitRGBA    *rgba);
void            _sit_rgba_init_from_hsla    (SitRGBA          *rgba,
                                             const SitHSLA    *hsla);
