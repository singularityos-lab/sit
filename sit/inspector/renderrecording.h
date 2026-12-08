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

#include <sit/display.h>
#include <sit/render.h>

#include "inspector/recording.h"

G_BEGIN_DECLS

#define SIT_TYPE_INSPECTOR_RENDER_RECORDING            (sit_inspector_render_recording_get_type())
#define SIT_INSPECTOR_RENDER_RECORDING(obj)            (G_TYPE_CHECK_INSTANCE_CAST((obj), SIT_TYPE_INSPECTOR_RENDER_RECORDING, SitInspectorRenderRecording))
#define SIT_INSPECTOR_RENDER_RECORDING_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST((klass), SIT_TYPE_INSPECTOR_RENDER_RECORDING, SitInspectorRenderRecordingClass))
#define SIT_INSPECTOR_IS_RENDER_RECORDING(obj)         (G_TYPE_CHECK_INSTANCE_TYPE((obj), SIT_TYPE_INSPECTOR_RENDER_RECORDING))
#define SIT_INSPECTOR_IS_RENDER_RECORDING_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE((klass), SIT_TYPE_INSPECTOR_RENDER_RECORDING))
#define SIT_INSPECTOR_RENDER_RECORDING_GET_CLASS(obj)  (G_TYPE_INSTANCE_GET_CLASS((obj), SIT_TYPE_INSPECTOR_RENDER_RECORDING, SitInspectorRenderRecordingClass))


typedef struct _SitInspectorRenderRecordingPrivate SitInspectorRenderRecordingPrivate;

typedef struct _SitInspectorRenderRecording
{
  SitInspectorRecording parent;

  SitRectangle area;
  cairo_region_t *clip_region;
  SitRenderNode *node;
  SitRenderNode *profile_node;
  gpointer surface;
} SitInspectorRenderRecording;

typedef struct _SitInspectorRenderRecordingClass
{
  SitInspectorRecordingClass parent;
} SitInspectorRenderRecordingClass;

GType           sit_inspector_render_recording_get_type         (void);

SitInspectorRecording *
                sit_inspector_render_recording_new              (gint64                             timestamp,
                                                                 const SitRectangle                *area,
                                                                 const cairo_region_t              *clip_region,
                                                                 SitRenderNode                     *node,
                                                                 gpointer                           surface);

SitRenderNode * sit_inspector_render_recording_get_node         (SitInspectorRenderRecording       *recording);
SitRenderNode * sit_inspector_render_recording_get_profile_node (SitInspectorRenderRecording       *recording);
void            sit_inspector_render_recording_set_profile_node (SitInspectorRenderRecording       *recording,
                                                                 SitRenderNode                     *profile_node);
const cairo_region_t *
                sit_inspector_render_recording_get_clip_region  (SitInspectorRenderRecording       *recording);
const cairo_rectangle_int_t *
                sit_inspector_render_recording_get_area         (SitInspectorRenderRecording       *recording);

gpointer
                sit_inspector_render_recording_get_surface      (SitInspectorRenderRecording       *recording);

G_END_DECLS


// vim: set et sw=2 ts=2:
