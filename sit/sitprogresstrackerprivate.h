/*
 * Copyright © 2016 Endless Mobile Inc.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Authors: Matthew Watson <mattdangerw@gmail.com>
 */

#pragma once

#include <glib-object.h>
#include "sitcsseasevalueprivate.h"

G_BEGIN_DECLS

typedef enum {
  SIT_PROGRESS_STATE_BEFORE,
  SIT_PROGRESS_STATE_DURING,
  SIT_PROGRESS_STATE_AFTER,
} SitProgressState;

typedef struct _SitProgressTracker SitProgressTracker;

struct _SitProgressTracker
{
  guint64 last_frame_time;
  guint64 duration;
  double iteration;
  double iteration_count;
  gboolean is_running;
};

void                 sit_progress_tracker_init_copy           (SitProgressTracker *source,
                                                               SitProgressTracker *dest);

void                 sit_progress_tracker_start               (SitProgressTracker *tracker,
                                                               guint64 duration,
                                                               gint64 delay,
                                                               double iteration_count);

void                 sit_progress_tracker_finish              (SitProgressTracker *tracker);

void                 sit_progress_tracker_advance_frame       (SitProgressTracker *tracker,
                                                               guint64 frame_time);

void                 sit_progress_tracker_skip_frame          (SitProgressTracker *tracker,
                                                               guint64 frame_time);

SitProgressState     sit_progress_tracker_get_state           (SitProgressTracker *tracker);

double               sit_progress_tracker_get_iteration       (SitProgressTracker *tracker);

guint64              sit_progress_tracker_get_iteration_cycle (SitProgressTracker *tracker);

double               sit_progress_tracker_get_progress        (SitProgressTracker *tracker,
                                                               gboolean reverse);

double               sit_progress_tracker_get_ease_out_cubic  (SitProgressTracker *tracker,
                                                               gboolean reverse);

G_END_DECLS

