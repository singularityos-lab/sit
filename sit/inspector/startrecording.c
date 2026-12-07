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

#include "config.h"
#include <glib/gi18n-lib.h>

#include "startrecording.h"

G_DEFINE_TYPE (SitInspectorStartRecording, sit_inspector_start_recording, SIT_TYPE_INSPECTOR_RECORDING)

static void
sit_inspector_start_recording_finalize (GObject *object)
{
  //SitInspectorStartRecording *recording = SIT_INSPECTOR_START_RECORDING (object);

  G_OBJECT_CLASS (sit_inspector_start_recording_parent_class)->finalize (object);
}

static void
sit_inspector_start_recording_class_init (SitInspectorStartRecordingClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->finalize = sit_inspector_start_recording_finalize;
}

static void
sit_inspector_start_recording_init (SitInspectorStartRecording *vis)
{
}

SitInspectorRecording *
sit_inspector_start_recording_new (void)
{
  SitInspectorStartRecording *recording;

  recording = g_object_new (SIT_TYPE_INSPECTOR_START_RECORDING,
                            "timestamp", (gint64) 0,
                            NULL);

  return SIT_INSPECTOR_RECORDING (recording);
}

// vim: set et sw=2 ts=2:
