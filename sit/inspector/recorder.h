/*
 * Copyright (c) 2016 Red Hat, Inc.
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

#include <sit/sitwidget.h>

#define SIT_TYPE_INSPECTOR_RECORDER            (sit_inspector_recorder_get_type())
#define SIT_INSPECTOR_RECORDER(obj)            (G_TYPE_CHECK_INSTANCE_CAST((obj), SIT_TYPE_INSPECTOR_RECORDER, SitInspectorRecorder))
#define SIT_INSPECTOR_IS_RECORDER(obj)         (G_TYPE_CHECK_INSTANCE_TYPE((obj), SIT_TYPE_INSPECTOR_RECORDER))

typedef struct _SitInspectorRecorder SitInspectorRecorder;

G_BEGIN_DECLS

GType           sit_inspector_recorder_get_type                 (void);

void            sit_inspector_recorder_set_recording            (SitInspectorRecorder   *recorder,
                                                                 gboolean                record);
gboolean        sit_inspector_recorder_is_recording             (SitInspectorRecorder   *recorder);
void            sit_inspector_recorder_record_single_frame      (SitInspectorRecorder   *recorder,
                                                                 gboolean                save_to_file);

void            sit_inspector_recorder_set_debug_nodes          (SitInspectorRecorder   *recorder,
                                                                 gboolean                debug_nodes);

void            sit_inspector_recorder_set_highlight_sequences  (SitInspectorRecorder   *recorder,
                                                                 gboolean                highlight_sequences);

void            sit_inspector_recorder_set_selected_sequence    (SitInspectorRecorder   *recorder,
                                                                 SitEventSequence       *sequence);

void            sit_inspector_recorder_record_render            (SitInspectorRecorder   *recorder,
                                                                 SitWidget              *widget,
                                                                 SitRenderer            *renderer,
                                                                 SitSurface             *surface,
                                                                 const cairo_region_t   *region,
                                                                 SitRenderNode          *node);

void            sit_inspector_recorder_record_event             (SitInspectorRecorder   *recorder,
                                                                 SitWidget              *widget,
                                                                 SitEvent               *event);
void            sit_inspector_recorder_trace_event              (SitInspectorRecorder   *recorder,
                                                                 SitEvent               *event,
                                                                 SitPropagationPhase     phase,
                                                                 SitWidget              *widget,
                                                                 SitEventController     *controller,
                                                                 SitWidget              *target,
                                                                 gboolean                handled);
void            sit_inspector_recorder_add_profile_node         (SitInspectorRecorder   *self,
                                                                 SitRenderNode          *node,
                                                                 SitRenderNode          *profile_node);

G_END_DECLS


// vim: set et sw=2 ts=2:
