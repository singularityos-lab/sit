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

#include "renderrecording.h"

G_DEFINE_TYPE (SitInspectorRenderRecording, sit_inspector_render_recording, SIT_TYPE_INSPECTOR_RECORDING)

static void
sit_inspector_render_recording_finalize (GObject *object)
{
  SitInspectorRenderRecording *recording = SIT_INSPECTOR_RENDER_RECORDING (object);

  g_clear_pointer (&recording->clip_region, cairo_region_destroy);
  g_clear_pointer (&recording->node, sit_render_node_unref);
  g_clear_pointer (&recording->profile_node, sit_render_node_unref);

  G_OBJECT_CLASS (sit_inspector_render_recording_parent_class)->finalize (object);
}

static void
sit_inspector_render_recording_class_init (SitInspectorRenderRecordingClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->finalize = sit_inspector_render_recording_finalize;
}

static void
sit_inspector_render_recording_init (SitInspectorRenderRecording *vis)
{
}

SitInspectorRecording *
sit_inspector_render_recording_new (gint64                timestamp,
                                    const SitRectangle   *area,
                                    const cairo_region_t *clip_region,
                                    SitRenderNode        *node,
                                    gpointer              surface)
{
  SitInspectorRenderRecording *recording;

  recording = g_object_new (SIT_TYPE_INSPECTOR_RENDER_RECORDING,
                            "timestamp", timestamp,
                            NULL);

  recording->area = *area;
  recording->clip_region = cairo_region_copy (clip_region);
  recording->node = sit_render_node_ref (node);
  recording->surface = surface;

  return SIT_INSPECTOR_RECORDING (recording);
}

SitRenderNode *
sit_inspector_render_recording_get_node (SitInspectorRenderRecording *recording)
{
  return recording->node;
}

SitRenderNode *
sit_inspector_render_recording_get_profile_node (SitInspectorRenderRecording *recording)
{
  return recording->profile_node;
}

void
sit_inspector_render_recording_set_profile_node (SitInspectorRenderRecording *recording,
                                                 SitRenderNode               *profile_node)
{
  g_clear_pointer (&recording->profile_node, sit_render_node_unref);
  if (profile_node)
    recording->profile_node = sit_render_node_ref (profile_node);
}

const cairo_region_t *
sit_inspector_render_recording_get_clip_region (SitInspectorRenderRecording *recording)
{
  return recording->clip_region;
}

const cairo_rectangle_int_t *
sit_inspector_render_recording_get_area (SitInspectorRenderRecording *recording)
{
  return &recording->area;
}

gpointer
sit_inspector_render_recording_get_surface (SitInspectorRenderRecording *recording)
{
  return recording->surface;
}

// vim: set et sw=2 ts=2:
