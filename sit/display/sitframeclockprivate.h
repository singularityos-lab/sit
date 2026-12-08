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

/* Uninstalled header, internal to SIT */

#pragma once

#include <sit/display/sitframeclock.h>
#include <sit/display/sitprofilerprivate.h>

G_BEGIN_DECLS

/**
 * SitFrameClock:
 * @parent_instance: The parent instance.
 */
struct _SitFrameClock
{
  GObject parent_instance;

  /*< private >*/
  SitFrameClockPrivate *priv;
};

/**
 * SitFrameClockClass:
 * @parent_class: The parent class.

 * @get_frame_time: Gets the time that should currently be used for
 *    animations.
 * @request_phase: Asks the frame clock to run a particular phase.
 * @begin_updating: Starts updates for an animation.
 * @end_updating: Stops updates for an animation.
 * @freeze: 
 * @thaw: 
 */
struct _SitFrameClockClass
{
  GObjectClass parent_class;

  /*< public >*/

  gint64   (* get_frame_time) (SitFrameClock *clock);

  void     (* request_phase)  (SitFrameClock      *clock,
                               SitFrameClockPhase  phase);
  void     (* begin_updating) (SitFrameClock      *clock);
  void     (* end_updating)   (SitFrameClock      *clock);

  void     (* freeze)         (SitFrameClock *clock);
  void     (* thaw)           (SitFrameClock *clock);

  /* signals */
  /* void (* flush_events)       (SitFrameClock *clock); */
  /* void (* before_paint)       (SitFrameClock *clock); */
  /* void (* update)             (SitFrameClock *clock); */
  /* void (* layout)             (SitFrameClock *clock); */
  /* void (* paint)              (SitFrameClock *clock); */
  /* void (* after_paint)        (SitFrameClock *clock); */
  /* void (* resume_events)      (SitFrameClock *clock); */
};

struct _SitFrameTimings
{
  /*< private >*/
  guint ref_count;

  gint64 frame_counter;
  guint64 cookie;
  gint64 frame_time;
  gint64 smoothed_frame_time;
  gint64 drawn_time;
  gint64 presentation_time;
  gint64 refresh_interval;
  gint64 predicted_presentation_time;

  gint64 layout_start_time;
  gint64 paint_start_time;
  gint64 frame_end_time;

  guint complete : 1;
  guint slept_before : 1;
};

void _sit_frame_clock_inhibit_freeze (SitFrameClock *clock);
void _sit_frame_clock_uninhibit_freeze (SitFrameClock *clock);
gboolean sit_frame_clock_is_frozen (SitFrameClock *clock);

void _sit_frame_clock_begin_frame         (SitFrameClock   *clock,
                                           gint64           monotonic_time);
void _sit_frame_clock_debug_print_timings (SitFrameClock   *clock,
                                           SitFrameTimings *timings);
void _sit_frame_clock_add_timings_to_profiler (SitFrameClock *frame_clock,
                                               SitFrameTimings *timings);

SitFrameTimings *_sit_frame_timings_new   (gint64           frame_counter);
gboolean         _sit_frame_timings_steal (SitFrameTimings *timings,
                                           gint64           frame_counter);

void _sit_frame_clock_emit_flush_events  (SitFrameClock *frame_clock);
void _sit_frame_clock_emit_before_paint  (SitFrameClock *frame_clock);
void _sit_frame_clock_emit_update        (SitFrameClock *frame_clock);
void _sit_frame_clock_emit_layout        (SitFrameClock *frame_clock);
void _sit_frame_clock_emit_paint         (SitFrameClock *frame_clock);
void _sit_frame_clock_emit_after_paint   (SitFrameClock *frame_clock);
void _sit_frame_clock_emit_resume_events (SitFrameClock *frame_clock);

G_END_DECLS

