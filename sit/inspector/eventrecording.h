/*
 * Copyright (c) 2021 Red Hat, Inc.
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

#include <sit/display.h>
#include <sit/render.h>
#include "sit/sitenums.h"
#include "sit/sitwidget.h"
#include "sit/siteventcontroller.h"

#include "inspector/recording.h"

G_BEGIN_DECLS

#define SIT_TYPE_INSPECTOR_EVENT_RECORDING            (sit_inspector_event_recording_get_type())
#define SIT_INSPECTOR_EVENT_RECORDING(obj)            (G_TYPE_CHECK_INSTANCE_CAST((obj), SIT_TYPE_INSPECTOR_EVENT_RECORDING, SitInspectorEventRecording))
#define SIT_INSPECTOR_EVENT_RECORDING_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST((klass), SIT_TYPE_INSPECTOR_EVENT_RECORDING, SitInspectorEventRecordingClass))
#define SIT_INSPECTOR_IS_EVENT_RECORDING(obj)         (G_TYPE_CHECK_INSTANCE_TYPE((obj), SIT_TYPE_INSPECTOR_EVENT_RECORDING))
#define SIT_INSPECTOR_IS_EVENT_RECORDING_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE((klass), SIT_TYPE_INSPECTOR_EVENT_RECORDING))
#define SIT_INSPECTOR_EVENT_RECORDING_GET_CLASS(obj)  (G_TYPE_INSTANCE_GET_CLASS((obj), SIT_TYPE_INSPECTOR_EVENT_RECORDING, SitInspectorEventRecordingClass))


typedef struct _SitInspectorEventRecordingPrivate SitInspectorEventRecordingPrivate;

typedef struct
{
  SitPropagationPhase phase;
  GType widget_type;
  graphene_rect_t bounds;
  GType controller_type;
  gboolean handled;
} EventTrace;

typedef struct _SitInspectorEventRecording
{
  SitInspectorRecording parent;

  SitEvent *event;
  GType target_type;
  graphene_rect_t bounds;
  GArray *traces;
} SitInspectorEventRecording;

typedef struct _SitInspectorEventRecordingClass
{
  SitInspectorRecordingClass parent;
} SitInspectorEventRecordingClass;

GType           sit_inspector_event_recording_get_type      (void);

SitInspectorRecording *
                sit_inspector_event_recording_new            (gint64    timestamp,
                                                              SitEvent *event);

SitEvent *      sit_inspector_event_recording_get_event      (SitInspectorEventRecording       *recording);

void            sit_inspector_event_recording_add_trace      (SitInspectorEventRecording       *recording,
                                                              SitPropagationPhase               phase,
                                                              SitWidget                        *widget,
                                                              SitEventController               *controller,
                                                              SitWidget                        *target,
                                                              gboolean                          handled);

EventTrace *   sit_inspector_event_recording_get_traces      (SitInspectorEventRecording       *recording,
                                                              gsize                            *n_traces);
GType          sit_inspector_event_recording_get_target_type (SitInspectorEventRecording       *recording);
void           sit_inspector_event_recording_get_target_bounds (SitInspectorEventRecording     *recording,
                                                                graphene_rect_t                *bounds);

G_END_DECLS


// vim: set et sw=2 ts=2:
