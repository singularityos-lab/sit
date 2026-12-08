/*
 * Copyright © 2018 Benjamin Otte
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
 * Authors: Benjamin Otte <otte@gnome.org>
 */

#include "config.h"

#include "sitgstpaintableprivate.h"
#include "sitgstsinkprivate.h"

#include <sit/sit.h>
#include <gst/play/play.h>
#include <graphene.h>

#include <math.h>


struct _SitGstPaintable
{
  GObject parent_instance;

  SitPaintable *image;
  double pixel_aspect_ratio;
  graphene_rect_t viewport;
  int orientation;

  SitSurface *surface;
};

struct _SitGstPaintableClass
{
  GObjectClass parent_class;
};

static gboolean
is_orientation_rotated (int orientation)
{
  switch (orientation)
    {
    case GST_VIDEO_ORIENTATION_90R:
    case GST_VIDEO_ORIENTATION_90L:
    case GST_VIDEO_ORIENTATION_UL_LR:
    case GST_VIDEO_ORIENTATION_UR_LL:
      return TRUE;
    default:
      return FALSE;
    }
}

static void
sit_gst_paintable_paintable_snapshot (SitPaintable *paintable,
                                      SitSnapshotBase  *snapshot,
                                      double        width,
                                      double        height)
{
  SitGstPaintable *self = SIT_GST_PAINTABLE (paintable);
  float sx, sy;

  if (!self->image)
    return;

  sit_snapshot_save (snapshot);

  sx = sit_paintable_get_intrinsic_width (self->image) / self->viewport.size.width;
  sy = sit_paintable_get_intrinsic_height (self->image) / self->viewport.size.height;

  sit_snapshot_push_clip (snapshot, &GRAPHENE_RECT_INIT (0, 0, width, height));

  sit_snapshot_translate (snapshot,
                          &GRAPHENE_POINT_INIT (-self->viewport.origin.x * width / self->viewport.size.width,
                                                -self->viewport.origin.y * height / self->viewport.size.height));

  if (self->orientation != GST_VIDEO_ORIENTATION_IDENTITY)
    {
      sit_snapshot_translate (snapshot, &GRAPHENE_POINT_INIT (width / 2, height / 2));

      switch (self->orientation)
        {
        case GST_VIDEO_ORIENTATION_90R:
          sit_snapshot_rotate (snapshot, 90.0);
          break;
        case GST_VIDEO_ORIENTATION_180:
          sit_snapshot_scale (snapshot, -1.0, -1.0);
          break;
        case GST_VIDEO_ORIENTATION_90L:
          sit_snapshot_rotate (snapshot, 270.0);
          break;
        case GST_VIDEO_ORIENTATION_HORIZ:
          sit_snapshot_scale (snapshot, -1.0, 1.0);
          break;
        case GST_VIDEO_ORIENTATION_VERT:
          sit_snapshot_scale (snapshot, 1.0, -1.0);
          break;
        case GST_VIDEO_ORIENTATION_UL_LR:
          sit_snapshot_rotate (snapshot, 90.0);
          sit_snapshot_scale (snapshot, 1.0, -1.0);
          break;
        case GST_VIDEO_ORIENTATION_UR_LL:
          sit_snapshot_rotate (snapshot, 270.0);
          sit_snapshot_scale (snapshot, 1.0, -1.0);
          break;
        default:
          g_assert_not_reached ();
          break;
        }

      if (is_orientation_rotated (self->orientation))
        sit_snapshot_translate (snapshot, &GRAPHENE_POINT_INIT (-height / 2, -width / 2));
      else
        sit_snapshot_translate (snapshot, &GRAPHENE_POINT_INIT (-width / 2, -height / 2));
    }

  if (is_orientation_rotated (self->orientation))
    sit_paintable_snapshot (self->image, snapshot, height * sy, width * sx);
  else
    sit_paintable_snapshot (self->image, snapshot, width * sx, height *sy);

  sit_snapshot_pop (snapshot);
  sit_snapshot_restore (snapshot);
}

static SitPaintable *
sit_gst_paintable_paintable_get_current_image (SitPaintable *paintable)
{
  SitGstPaintable *self = SIT_GST_PAINTABLE (paintable);

  if (self->image)
    return SIT_PAINTABLE (g_object_ref (self->image));

  return sit_paintable_new_empty (0, 0);
}

static int
sit_gst_paintable_paintable_get_intrinsic_width (SitPaintable *paintable)
{
  SitGstPaintable *self = SIT_GST_PAINTABLE (paintable);

  if (self->image)
    {
      if (is_orientation_rotated (self->orientation))
        return round (self->viewport.size.height);
      else
        return round (self->viewport.size.width);
    }

  return 0;
}

static int
sit_gst_paintable_paintable_get_intrinsic_height (SitPaintable *paintable)
{
  SitGstPaintable *self = SIT_GST_PAINTABLE (paintable);

  if (self->image)
    {
      if (is_orientation_rotated (self->orientation))
        return ceil (self->viewport.size.width);
      else
        return ceil (self->viewport.size.height);
    }

  return 0;
}

static double
sit_gst_paintable_paintable_get_intrinsic_aspect_ratio (SitPaintable *paintable)
{
  SitGstPaintable *self = SIT_GST_PAINTABLE (paintable);

  if (self->image)
    {
      if (is_orientation_rotated (self->orientation))
        return self->viewport.size.height / self->viewport.size.width;
      else
        return self->viewport.size.width / self->viewport.size.height;
    }

  return 0.0;
};

static void
sit_gst_paintable_paintable_init (SitPaintableInterface *iface)
{
  iface->snapshot = sit_gst_paintable_paintable_snapshot;
  iface->get_current_image = sit_gst_paintable_paintable_get_current_image;
  iface->get_intrinsic_width = sit_gst_paintable_paintable_get_intrinsic_width;
  iface->get_intrinsic_height = sit_gst_paintable_paintable_get_intrinsic_height;
  iface->get_intrinsic_aspect_ratio = sit_gst_paintable_paintable_get_intrinsic_aspect_ratio;
}

static GstElement *
sit_gst_paintable_video_renderer_create_video_sink (GstPlayVideoRenderer *renderer,
                                                    GstPlay              *play)
{
  SitGstPaintable *self = SIT_GST_PAINTABLE (renderer);
  GstElement *sink;
  gboolean uses_gl;
  SitDisplay *display;
  SitGLContext *context;
  GError *error = NULL;

  if (self->surface)
    display = sit_surface_get_display (self->surface);
  else
    display = sit_display_get_default ();

  context = sit_display_create_gl_context (display, &error);
  if (context == NULL)
    {
      GST_INFO ("failed to create SIT GL context: %s", error->message);
      g_error_free (error);
    }
  else if (!sit_gl_context_realize (context, &error))
    {
      GST_INFO ("failed to realize SIT GL context: %s", error->message);
      g_clear_object (&context);
      g_error_free (error);
    }

  sink = g_object_new (SIT_TYPE_GST_SINK,
                       "paintable", self,
                       "gl-context", context,
                       "display", display,
                       NULL);

  g_object_get (SIT_GST_SINK (sink), "uses-gl", &uses_gl, NULL);

  if (uses_gl)
    {
      GstElement *glsinkbin;

      glsinkbin = gst_element_factory_make ("glsinkbin", NULL);

      if (glsinkbin)
        {
          g_object_set (glsinkbin, "sink", sink, NULL);
          sink = glsinkbin;
        }
    }
  else
    {
      if (context != NULL)
        {
          g_warning ("GstGL context creation failed, falling back to non-GL playback");

          g_object_unref (sink);
          sink = g_object_new (SIT_TYPE_GST_SINK,
                               "paintable", self,
                               "display", display,
                               NULL);
        }
    }

  g_clear_object (&context);

  return sink;
}

static void
sit_gst_paintable_video_renderer_init (GstPlayVideoRendererInterface *iface)
{
  iface->create_video_sink = sit_gst_paintable_video_renderer_create_video_sink;
}

G_DEFINE_TYPE_WITH_CODE (SitGstPaintable, sit_gst_paintable, G_TYPE_OBJECT,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_PAINTABLE,
                                                sit_gst_paintable_paintable_init)
                         G_IMPLEMENT_INTERFACE (GST_TYPE_PLAY_VIDEO_RENDERER,
                                                sit_gst_paintable_video_renderer_init));

static void
sit_gst_paintable_dispose (GObject *object)
{
  SitGstPaintable *self = SIT_GST_PAINTABLE (object);
  
  g_clear_object (&self->image);

  G_OBJECT_CLASS (sit_gst_paintable_parent_class)->dispose (object);
}

static void
sit_gst_paintable_class_init (SitGstPaintableClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->dispose = sit_gst_paintable_dispose;
}

static void
sit_gst_paintable_init (SitGstPaintable *self)
{
}

SitPaintable *
sit_gst_paintable_new (void)
{
  return g_object_new (SIT_TYPE_GST_PAINTABLE, NULL);
}

void
sit_gst_paintable_realize (SitGstPaintable *self,
                           SitSurface      *surface)
{
  if (self->surface)
    return;

  self->surface = surface;
}

void
sit_gst_paintable_unrealize (SitGstPaintable *self,
                             SitSurface      *surface)
{
  /* XXX: We could be smarter here and:
   * - track how often we were realized with that surface
   * - track alternate surfaces
   */

  if (self->surface == surface)
    self->surface = NULL;
}

static void
sit_gst_paintable_set_paintable (SitGstPaintable       *self,
                                 SitPaintable          *paintable,
                                 double                 pixel_aspect_ratio,
                                 const graphene_rect_t *viewport,
                                 int                    orientation)
{
  gboolean size_changed;

  if (self->image == paintable)
    return;

  if (self->image == NULL ||
      is_orientation_rotated (self->orientation) != is_orientation_rotated (orientation) ||
      sit_paintable_get_intrinsic_height (self->image) != sit_paintable_get_intrinsic_height (paintable) ||
      !G_APPROX_VALUE (self->pixel_aspect_ratio * sit_paintable_get_intrinsic_width (self->image),
                       pixel_aspect_ratio * sit_paintable_get_intrinsic_width (paintable),
                       FLT_EPSILON) ||
      !G_APPROX_VALUE (sit_paintable_get_intrinsic_aspect_ratio (self->image),
                       sit_paintable_get_intrinsic_aspect_ratio (paintable),
                       FLT_EPSILON) ||
      !graphene_rect_equal (viewport, &self->viewport))
    size_changed = TRUE;
  else
    size_changed = FALSE;

  g_set_object (&self->image, paintable);
  self->pixel_aspect_ratio = pixel_aspect_ratio;
  self->viewport = *viewport;
  self->orientation = orientation;

  if (size_changed)
    sit_paintable_invalidate_size (SIT_PAINTABLE (self));

  sit_paintable_invalidate_contents (SIT_PAINTABLE (self));
}

typedef struct _SetTextureInvocation SetTextureInvocation;

struct _SetTextureInvocation {
  SitGstPaintable *paintable;
  SitTexture      *texture;
  double           pixel_aspect_ratio;
  graphene_rect_t  viewport;
  int              orientation;
};

static void
set_texture_invocation_free (SetTextureInvocation *invoke)
{
  g_object_unref (invoke->paintable);
  g_object_unref (invoke->texture);

  g_free (invoke);
}

static gboolean
sit_gst_paintable_set_texture_invoke (gpointer data)
{
  SetTextureInvocation *invoke = data;

  sit_gst_paintable_set_paintable (invoke->paintable,
                                   SIT_PAINTABLE (invoke->texture),
                                   invoke->pixel_aspect_ratio,
                                   &invoke->viewport,
                                   invoke->orientation);

  return G_SOURCE_REMOVE;
}

void
sit_gst_paintable_queue_set_texture (SitGstPaintable       *self,
                                     SitTexture            *texture,
                                     double                 pixel_aspect_ratio,
                                     const graphene_rect_t *viewport,
                                     int                    orientation)
{
  SetTextureInvocation *invoke;

  invoke = g_new0 (SetTextureInvocation, 1);
  invoke->paintable = g_object_ref (self);
  invoke->texture = g_object_ref (texture);
  invoke->pixel_aspect_ratio = pixel_aspect_ratio;
  invoke->viewport = *viewport;
  invoke->orientation = orientation;

  g_main_context_invoke_full (NULL,
                              G_PRIORITY_DEFAULT,
                              sit_gst_paintable_set_texture_invoke,
                              invoke,
                              (GDestroyNotify) set_texture_invocation_free);
}

