/* SIT - The GIMP Drawing Kit
 * Copyright (C) 2012 Red Hat, Inc.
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

#if !defined (__SIT_DISPLAY_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/display.h> can be included directly."
#endif

#include <sit/display/sitdisplaytypes.h>

G_BEGIN_DECLS

typedef struct _SitFrameTimings SitFrameTimings;

SIT_AVAILABLE_IN_ALL
GType            sit_frame_timings_get_type (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitFrameTimings *sit_frame_timings_ref   (SitFrameTimings *timings);
SIT_AVAILABLE_IN_ALL
void             sit_frame_timings_unref (SitFrameTimings *timings);

SIT_AVAILABLE_IN_ALL
gint64           sit_frame_timings_get_frame_counter     (SitFrameTimings *timings);
SIT_AVAILABLE_IN_ALL
gboolean         sit_frame_timings_get_complete          (SitFrameTimings *timings);
SIT_AVAILABLE_IN_ALL
gint64           sit_frame_timings_get_frame_time        (SitFrameTimings *timings);
SIT_AVAILABLE_IN_ALL
gint64           sit_frame_timings_get_presentation_time (SitFrameTimings *timings);
SIT_AVAILABLE_IN_ALL
gint64           sit_frame_timings_get_refresh_interval  (SitFrameTimings *timings);

SIT_AVAILABLE_IN_ALL
gint64           sit_frame_timings_get_predicted_presentation_time (SitFrameTimings *timings);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitFrameTimings, sit_frame_timings_unref)

G_END_DECLS

