/* SIT - The GIMP Drawing Kit
 * Copyright (C) 1995-1997 Peter Mattis, Spencer Kimball and Josh MacDonald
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
 * License along with this library; if not, see <http://www.gnu.org/licenses/>.
 */

/*
 * Modified by the GTK+ Team and others 1997-2010.  See the AUTHORS
 * file for a list of people on the GTK+ Team.  See the ChangeLog
 * files for a list of changes.  These files are distributed with
 * SIT at ftp://ftp.gtk.org/pub/gtk/.
 */

#pragma once

#if !defined (__SIT_DISPLAY_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/display.h> can be included directly."
#endif

#include <sit/display/sitframetimings.h>

G_BEGIN_DECLS

#define SIT_TYPE_FRAME_CLOCK            (sit_frame_clock_get_type ())
#define SIT_FRAME_CLOCK(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_FRAME_CLOCK, SitFrameClock))
#define SIT_FRAME_CLOCK_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_FRAME_CLOCK, SitFrameClockClass))
#define SIT_IS_FRAME_CLOCK(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_FRAME_CLOCK))
#define SIT_IS_FRAME_CLOCK_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_FRAME_CLOCK))
#define SIT_FRAME_CLOCK_GET_CLASS(obj)  (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_FRAME_CLOCK, SitFrameClockClass))

typedef struct _SitFrameClock              SitFrameClock;
typedef struct _SitFrameClockPrivate       SitFrameClockPrivate;
typedef struct _SitFrameClockClass         SitFrameClockClass;

/**
 * SitFrameClockPhase:
 * @SIT_FRAME_CLOCK_PHASE_NONE: no phase
 * @SIT_FRAME_CLOCK_PHASE_FLUSH_EVENTS: corresponds to SitFrameClock::flush-events. Should not be handled by applications.
 * @SIT_FRAME_CLOCK_PHASE_BEFORE_PAINT: corresponds to SitFrameClock::before-paint. Should not be handled by applications.
 * @SIT_FRAME_CLOCK_PHASE_UPDATE: corresponds to SitFrameClock::update.
 * @SIT_FRAME_CLOCK_PHASE_LAYOUT: corresponds to SitFrameClock::layout. Should not be handled by applications.
 * @SIT_FRAME_CLOCK_PHASE_PAINT: corresponds to SitFrameClock::paint.
 * @SIT_FRAME_CLOCK_PHASE_RESUME_EVENTS: corresponds to SitFrameClock::resume-events. Should not be handled by applications.
 * @SIT_FRAME_CLOCK_PHASE_AFTER_PAINT: corresponds to SitFrameClock::after-paint. Should not be handled by applications.
 *
 * Used to represent the different paint clock phases that can be requested.
 *
 * The elements of the enumeration correspond to the signals of `SitFrameClock`.
 */
typedef enum {
  SIT_FRAME_CLOCK_PHASE_NONE          = 0,
  SIT_FRAME_CLOCK_PHASE_FLUSH_EVENTS  = 1 << 0,
  SIT_FRAME_CLOCK_PHASE_BEFORE_PAINT  = 1 << 1,
  SIT_FRAME_CLOCK_PHASE_UPDATE        = 1 << 2,
  SIT_FRAME_CLOCK_PHASE_LAYOUT        = 1 << 3,
  SIT_FRAME_CLOCK_PHASE_PAINT         = 1 << 4,
  SIT_FRAME_CLOCK_PHASE_RESUME_EVENTS = 1 << 5,
  SIT_FRAME_CLOCK_PHASE_AFTER_PAINT   = 1 << 6
} SitFrameClockPhase;

SIT_AVAILABLE_IN_ALL
GType    sit_frame_clock_get_type             (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
gint64   sit_frame_clock_get_frame_time            (SitFrameClock *frame_clock);

SIT_AVAILABLE_IN_ALL
void               sit_frame_clock_request_phase (SitFrameClock      *frame_clock,
                                                  SitFrameClockPhase  phase);

SIT_AVAILABLE_IN_ALL
void               sit_frame_clock_begin_updating (SitFrameClock      *frame_clock);
SIT_AVAILABLE_IN_ALL
void               sit_frame_clock_end_updating   (SitFrameClock      *frame_clock);

/* Frame history */
SIT_AVAILABLE_IN_ALL
gint64           sit_frame_clock_get_frame_counter (SitFrameClock *frame_clock);
SIT_AVAILABLE_IN_ALL
gint64           sit_frame_clock_get_history_start (SitFrameClock *frame_clock);
SIT_AVAILABLE_IN_ALL
SitFrameTimings *sit_frame_clock_get_timings       (SitFrameClock *frame_clock,
                                                    gint64         frame_counter);

SIT_AVAILABLE_IN_ALL
SitFrameTimings *sit_frame_clock_get_current_timings (SitFrameClock *frame_clock);

SIT_AVAILABLE_IN_ALL
void sit_frame_clock_get_refresh_info (SitFrameClock *frame_clock,
                                       gint64         base_time,
                                       gint64        *refresh_interval_return,
                                       gint64        *presentation_time_return);

SIT_AVAILABLE_IN_ALL
double sit_frame_clock_get_fps (SitFrameClock *frame_clock);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitFrameClock, g_object_unref)

G_END_DECLS

