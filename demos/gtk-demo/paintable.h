#pragma once

#include <sit/sit.h>

void            sit_nuclear_snapshot           (SitSnapshot     *snapshot,
                                                const GdkRGBA   *foreground,
                                                const GdkRGBA   *background,
                                                double           width,
                                                double           height,
                                                double           rotation);

GdkPaintable *  sit_nuclear_icon_new            (double          rotation);
GdkPaintable *  sit_nuclear_animation_new       (gboolean        draw_background);
SitMediaStream *sit_nuclear_media_stream_new    (void);
