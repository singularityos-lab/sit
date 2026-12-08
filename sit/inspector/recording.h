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

#include <glib-object.h>

#define SIT_TYPE_INSPECTOR_RECORDING            (sit_inspector_recording_get_type())
#define SIT_INSPECTOR_RECORDING(obj)            (G_TYPE_CHECK_INSTANCE_CAST((obj), SIT_TYPE_INSPECTOR_RECORDING, SitInspectorRecording))
#define SIT_INSPECTOR_RECORDING_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST((klass), SIT_TYPE_INSPECTOR_RECORDING, SitInspectorRecordingClass))
#define SIT_INSPECTOR_IS_RECORDING(obj)         (G_TYPE_CHECK_INSTANCE_TYPE((obj), SIT_TYPE_INSPECTOR_RECORDING))
#define SIT_INSPECTOR_IS_RECORDING_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE((klass), SIT_TYPE_INSPECTOR_RECORDING))
#define SIT_INSPECTOR_RECORDING_GET_CLASS(obj)  (G_TYPE_INSTANCE_GET_CLASS((obj), SIT_TYPE_INSPECTOR_RECORDING, SitInspectorRecordingClass))


typedef struct _SitInspectorRecordingPrivate SitInspectorRecordingPrivate;

typedef struct _SitInspectorRecording
{
  GObject parent;

  gint64 timestamp;
} SitInspectorRecording;

typedef struct _SitInspectorRecordingClass
{
  GObjectClass parent;
} SitInspectorRecordingClass;

G_BEGIN_DECLS

GType           sit_inspector_recording_get_type                (void);

gint64          sit_inspector_recording_get_timestamp           (SitInspectorRecording  *recording);

G_END_DECLS


// vim: set et sw=2 ts=2:
