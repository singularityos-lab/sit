#pragma once

#include <sit/sit.h>

void            sit_nuclear_snapshot           (SitSnapshot     *snapshot,
                                                const SitRGBA   *foreground,
                                                const SitRGBA   *background,
                                                double           width,
                                                double           height,
                                                double           rotation);

SitPaintable *  sit_nuclear_icon_new            (double          rotation);
SitPaintable *  sit_nuclear_animation_new       (gboolean        draw_background);
SitMediaStream *sit_nuclear_media_stream_new    (void);
