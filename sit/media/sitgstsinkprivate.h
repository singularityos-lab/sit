/*
 * GStreamer
 * Copyright (C) 2015 Matthew Waters <matthew@centricular.com>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library; if not, write to the
 * Free Software Foundation, Inc., 51 Franklin St, Fifth Floor,
 * Boston, MA 02110-1301, USA.
 */

#pragma once

#include "sitgstpaintableprivate.h"

#include <gst/gst.h>
#define GST_USE_UNSTABLE_API
#include <gst/gl/gl.h>
#include <gst/video/gstvideosink.h>
#include <gst/video/video.h>

#define SIT_TYPE_GST_SINK            (sit_gst_sink_get_type())
#define SIT_GST_SINK(obj)            (G_TYPE_CHECK_INSTANCE_CAST((obj),SIT_TYPE_GST_SINK,SitGstSink))
#define SIT_GST_SINK_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST((klass),SIT_TYPE_GST_SINK,SitGstSinkClass))
#define SIT_GST_SINK_GET_CLASS(obj)  (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_GST_SINK, SitGstSinkClass))
#define GST_IS_SIT_BASE_SINK(obj)         (G_TYPE_CHECK_INSTANCE_TYPE((obj),SIT_TYPE_GST_SINK))
#define GST_IS_SIT_BASE_SINK_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE((klass),SIT_TYPE_GST_SINK))
#define SIT_GST_SINK_CAST(obj)       ((SitGstSink*)(obj))

G_BEGIN_DECLS

typedef struct _SitGstSink SitGstSink;
typedef struct _SitGstSinkClass SitGstSinkClass;

struct _SitGstSink
{
  /* <private> */
  GstVideoSink         parent;

  GstVideoInfo         v_info;
  GstVideoInfoDmaDrm   drm_info;
  GstBufferPool       *pool;

  SitGstPaintable     *paintable;
  SitDisplay          *sit_display;
  SitGLContext        *sit_context;
  GstGLDisplay        *gst_display;
  GstGLContext        *gst_sit_context;
  GstGLContext        *gst_context;
  SitColorState       *color_state;
  gboolean             uses_gl;
  int                  orientation;
};

struct _SitGstSinkClass
{
  GstVideoSinkClass object_class;
};

GType sit_gst_sink_get_type (void);

G_END_DECLS
