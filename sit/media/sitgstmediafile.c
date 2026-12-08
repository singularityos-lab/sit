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

#include "sitgstmediafileprivate.h"
#include "sitgstpaintableprivate.h"
#include "sitmodulesprivate.h"
#include "sitgstbinprivate.h"

#include <gst/play/play.h>

struct _SitGstMediaFile
{
  SitMediaFile parent_instance;

  GstPlay *play;
  GstPlaySignalAdapter *play_adapter;
  SitPaintable *paintable;
  GstElement *playbin;
};

struct _SitGstMediaFileClass
{
  SitMediaFileClass parent_class;
};

#define TO_GST_TIME(ts) ((ts) * (GST_SECOND / G_USEC_PER_SEC))
#define FROM_GST_TIME(ts) ((ts) / (GST_SECOND / G_USEC_PER_SEC))

static GQuark loop_quark;
static GQuark source_quark;

static void
sit_gst_media_file_paintable_snapshot (SitPaintable *paintable,
                                       SitSnapshotBase  *snapshot,
                                       double        width,
                                       double        height)
{
  SitGstMediaFile *self = SIT_GST_MEDIA_FILE (paintable);

  sit_paintable_snapshot (self->paintable, snapshot, width, height);
}

static SitPaintable *
sit_gst_media_file_paintable_get_current_image (SitPaintable *paintable)
{
  SitGstMediaFile *self = SIT_GST_MEDIA_FILE (paintable);

  return sit_paintable_get_current_image (self->paintable);
}

static int
sit_gst_media_file_paintable_get_intrinsic_width (SitPaintable *paintable)
{
  SitGstMediaFile *self = SIT_GST_MEDIA_FILE (paintable);

  return sit_paintable_get_intrinsic_width (self->paintable);
}

static int
sit_gst_media_file_paintable_get_intrinsic_height (SitPaintable *paintable)
{
  SitGstMediaFile *self = SIT_GST_MEDIA_FILE (paintable);

  return sit_paintable_get_intrinsic_height (self->paintable);
}

static double sit_gst_media_file_paintable_get_intrinsic_aspect_ratio (SitPaintable *paintable)
{
  SitGstMediaFile *self = SIT_GST_MEDIA_FILE (paintable);

  return sit_paintable_get_intrinsic_aspect_ratio (self->paintable);
};

static void
sit_gst_media_file_paintable_init (SitPaintableInterface *iface)
{
  iface->snapshot = sit_gst_media_file_paintable_snapshot;
  iface->get_current_image = sit_gst_media_file_paintable_get_current_image;
  iface->get_intrinsic_width = sit_gst_media_file_paintable_get_intrinsic_width;
  iface->get_intrinsic_height = sit_gst_media_file_paintable_get_intrinsic_height;
  iface->get_intrinsic_aspect_ratio = sit_gst_media_file_paintable_get_intrinsic_aspect_ratio;
}

SIT_DEFINE_BUILTIN_MODULE_TYPE_WITH_CODE (SitGstMediaFile, sit_gst_media_file, SIT_TYPE_MEDIA_FILE,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_PAINTABLE,
                                                sit_gst_media_file_paintable_init);
                         g_io_extension_point_implement (SIT_MEDIA_FILE_EXTENSION_POINT_NAME,
                                                         g_define_type_id,
                                                         "gstreamer",
                                                         20);
                         gst_init (NULL, NULL))

static void
sit_gst_media_file_ensure_prepared (SitGstMediaFile *self)
{
  GstPlayMediaInfo *media_info;

  if (sit_media_stream_is_prepared (SIT_MEDIA_STREAM (self)))
    return;

  media_info = gst_play_get_media_info (self->play);
  if (media_info)
    {
      GstClockTime duration = gst_play_media_info_get_duration (media_info);

      sit_media_stream_stream_prepared (SIT_MEDIA_STREAM (self),
                                        gst_play_media_info_get_number_of_audio_streams (media_info) > 0,
                                        gst_play_media_info_get_number_of_video_streams (media_info) > 0,
                                        gst_play_media_info_is_seekable (media_info),
                                        duration == GST_CLOCK_TIME_NONE ? 0 : FROM_GST_TIME (duration));

      g_object_unref (media_info);
    }
  else
    {
      /* Assuming everything exists is better for the user than pretending it doesn't exist.
       * Better to be able to control non-existing audio than not be able to control existing audio.
       *
       * Only for seeking we can't do a thing, because with 0 duration we can't seek anywhere.
       */
      sit_media_stream_stream_prepared (SIT_MEDIA_STREAM (self),
                                        TRUE,
                                        TRUE,
                                        FALSE,
                                        0);
    }
}

static void
sit_gst_media_file_update_loop (SitGstMediaFile *self)
{
  g_object_set_qdata (G_OBJECT (self->playbin), loop_quark,
                      GINT_TO_POINTER (sit_media_stream_get_loop (SIT_MEDIA_STREAM (self)) &&
                                       sit_media_stream_get_playing (SIT_MEDIA_STREAM (self))));
}

static void
sit_gst_media_file_about_to_finish_cb (GstElement *playbin,
                                      gpointer    data)
{
  /* This signal runs on a streaming thread, so don't access SIT objects. */
  if (g_object_get_qdata (G_OBJECT (playbin), loop_quark))
    g_object_set (playbin, "uri", "sit-media-stream://", NULL);
}

static void
sit_gst_media_file_position_updated_cb (GstPlaySignalAdapter *adapter,
                                        GstClockTime          time,
                                        SitGstMediaFile      *self)
{
  sit_gst_media_file_ensure_prepared (self);

  sit_media_stream_update (SIT_MEDIA_STREAM (self), FROM_GST_TIME (time));
}

static void
sit_gst_media_file_media_info_updated_cb (GstPlaySignalAdapter *adapter,
                                          GstPlayMediaInfo     *media_info,
                                          SitGstMediaFile      *self)
{
  /* clock_time == 0: https://gitlab.freedesktop.org/gstreamer/gst-plugins-bad/-/issues/1588
   * GstPlayer's first media-info-updated comes with 0 duration
   *
   * clock_time == -1: Seen on loading an audio-only ogg
   */
  GstClockTime clock_time = gst_play_media_info_get_duration (media_info);
  if (clock_time == 0 || clock_time == -1)
    return;

  sit_gst_media_file_ensure_prepared (self);
}

static void
sit_gst_media_file_seek_done_cb (GstPlaySignalAdapter *adapter,
                                 GstClockTime          time,
                                 SitGstMediaFile      *self)
{
  /* if we're not seeking, we're doing the loop seek-back after EOS */
  if (sit_media_stream_is_seeking (SIT_MEDIA_STREAM (self)))
    sit_media_stream_seek_success (SIT_MEDIA_STREAM (self));
  sit_media_stream_update (SIT_MEDIA_STREAM (self), FROM_GST_TIME (time));
}

static void
sit_gst_media_file_error_cb (GstPlaySignalAdapter *adapter,
                             GError               *error,
                             GstStructure         *details,
                             SitGstMediaFile      *self)
{
  if (sit_media_stream_get_error (SIT_MEDIA_STREAM (self)))
    return;

  sit_media_stream_gerror (SIT_MEDIA_STREAM (self),
                           g_error_copy (error));
}

static void
sit_gst_media_file_end_of_stream_cb (GstPlaySignalAdapter *adapter,
                                     SitGstMediaFile      *self)
{
  sit_gst_media_file_ensure_prepared (self);

  if (sit_media_stream_get_ended (SIT_MEDIA_STREAM (self)))
    return;

  if (sit_media_stream_get_loop (SIT_MEDIA_STREAM (self)))
    {
      gst_play_seek (self->play, 0);
      return;
    }

  sit_media_stream_stream_ended (SIT_MEDIA_STREAM (self));
}

static void
sit_gst_media_file_source_setup_cb (GstElement      *playbin,
                                    GstElement      *source,
                                    gpointer         data)
{
  GObject *input;
  GInputStream *stream;

  g_return_if_fail (SIT_IS_GST_BIN (source));

  input = g_object_get_qdata (G_OBJECT (playbin), source_quark);

  if (G_IS_INPUT_STREAM (input))
    stream = g_object_ref (G_INPUT_STREAM (input));
  else if (G_IS_FILE (input))
    stream = G_INPUT_STREAM (g_file_read (G_FILE (input), NULL, NULL));
  else
    stream = NULL;

  g_return_if_fail (stream != NULL);

  sit_gst_bin_set_stream (SIT_GST_BIN (source), stream);

  g_clear_object (&stream);
}

static void
sit_gst_media_file_release_adapter (gpointer data,
                                    GObject *object)
{
  g_object_unref (data);
}

static void
sit_gst_media_file_destroy_play (SitGstMediaFile *self)
{
  if (self->play == NULL)
    return;

  g_signal_handlers_disconnect_by_func (self->play_adapter, sit_gst_media_file_media_info_updated_cb, self);
  g_signal_handlers_disconnect_by_func (self->play_adapter, sit_gst_media_file_position_updated_cb, self);
  g_signal_handlers_disconnect_by_func (self->play_adapter, sit_gst_media_file_end_of_stream_cb, self);
  g_signal_handlers_disconnect_by_func (self->play_adapter, sit_gst_media_file_seek_done_cb, self);
  g_signal_handlers_disconnect_by_func (self->play_adapter, sit_gst_media_file_error_cb, self);
  g_signal_handlers_disconnect_by_func (self->playbin, sit_gst_media_file_source_setup_cb, NULL);
  g_signal_handlers_disconnect_by_func (self, sit_gst_media_file_update_loop, NULL);
  g_signal_handlers_disconnect_by_func (self->playbin, sit_gst_media_file_about_to_finish_cb, NULL);
  /* Keep the bus watched until queued messages release the player on this context. */
  g_object_weak_ref (G_OBJECT (self->play), sit_gst_media_file_release_adapter, self->play_adapter);
  self->play_adapter = NULL;
  gst_play_stop (self->play);
  g_object_unref (self->play);
  g_object_unref (self->playbin);
  self->play = NULL;
}

static void
sit_gst_media_file_update_audio (SitMediaStream *stream,
                                 gboolean        muted,
                                 double          volume)
{
  SitGstMediaFile *self = SIT_GST_MEDIA_FILE (stream);

  if (self->play == NULL)
    return;

  gst_play_set_mute (self->play, muted);
  gst_play_set_volume (self->play, volume * volume * volume);
}

static void
sit_gst_media_file_create_play (SitGstMediaFile *file)
{
  SitGstMediaFile *self = SIT_GST_MEDIA_FILE (file);

  if (self->play != NULL)
    return;

  self->play = gst_play_new (GST_PLAY_VIDEO_RENDERER (g_object_ref (self->paintable)));
  sit_gst_media_file_update_audio (SIT_MEDIA_STREAM (self),
                                   sit_media_stream_get_muted (SIT_MEDIA_STREAM (self)),
                                   sit_media_stream_get_volume (SIT_MEDIA_STREAM (self)));
  self->play_adapter = gst_play_signal_adapter_new (self->play);
  g_signal_connect (self->play_adapter, "media-info-updated", G_CALLBACK (sit_gst_media_file_media_info_updated_cb), self);
  g_signal_connect (self->play_adapter, "position-updated", G_CALLBACK (sit_gst_media_file_position_updated_cb), self);
  g_signal_connect (self->play_adapter, "end-of-stream", G_CALLBACK (sit_gst_media_file_end_of_stream_cb), self);
  g_signal_connect (self->play_adapter, "seek-done", G_CALLBACK (sit_gst_media_file_seek_done_cb), self);
  g_signal_connect (self->play_adapter, "error", G_CALLBACK (sit_gst_media_file_error_cb), self);

  g_object_get (self->play, "pipeline", &self->playbin, NULL);
  g_signal_connect (self->playbin, "source-setup", G_CALLBACK (sit_gst_media_file_source_setup_cb), NULL);

  g_signal_connect (self, "notify::loop", G_CALLBACK (sit_gst_media_file_update_loop), NULL);
  g_signal_connect (self, "notify::playing", G_CALLBACK (sit_gst_media_file_update_loop), NULL);
  sit_gst_media_file_update_loop (self);
  g_signal_connect (self->playbin, "about-to-finish", G_CALLBACK (sit_gst_media_file_about_to_finish_cb), NULL);
}

static void
sit_gst_media_file_open (SitMediaFile *media_file)
{
  SitGstMediaFile *self = SIT_GST_MEDIA_FILE (media_file);
  GObject *source;

  sit_gst_media_file_create_play (self);

  source = G_OBJECT (sit_media_file_get_input_stream (media_file));
  if (source == NULL)
    source = G_OBJECT (sit_media_file_get_file (media_file));
  g_object_set_qdata_full (G_OBJECT (self->playbin), source_quark,
                          g_object_ref (source), g_object_unref);

  gst_play_set_uri (self->play, "sit-media-stream://");

  gst_play_pause (self->play);
}

static void
sit_gst_media_file_close (SitMediaFile *file)
{
  SitGstMediaFile *self = SIT_GST_MEDIA_FILE (file);

  sit_gst_media_file_destroy_play (self);
}

static gboolean
sit_gst_media_file_play (SitMediaStream *stream)
{
  SitGstMediaFile *self = SIT_GST_MEDIA_FILE (stream);

  if (self->play == NULL)
    return FALSE;

  gst_play_play (self->play);

  return TRUE;
}

static void
sit_gst_media_file_pause (SitMediaStream *stream)
{
  SitGstMediaFile *self = SIT_GST_MEDIA_FILE (stream);

  gst_play_pause (self->play);
}

static void
sit_gst_media_file_seek (SitMediaStream *stream,
                         gint64          timestamp)
{
  SitGstMediaFile *self = SIT_GST_MEDIA_FILE (stream);

  gst_play_seek (self->play, TO_GST_TIME (timestamp));
}

static void
sit_gst_media_file_realize (SitMediaStream *stream,
                            SitSurface     *surface)
{
  SitGstMediaFile *self = SIT_GST_MEDIA_FILE (stream);

  sit_gst_paintable_realize (SIT_GST_PAINTABLE (self->paintable), surface);
}

static void
sit_gst_media_file_unrealize (SitMediaStream *stream,
                              SitSurface     *surface)
{
  SitGstMediaFile *self = SIT_GST_MEDIA_FILE (stream);

  sit_gst_paintable_unrealize (SIT_GST_PAINTABLE (self->paintable), surface);
}

static void
sit_gst_media_file_dispose (GObject *object)
{
  SitGstMediaFile *self = SIT_GST_MEDIA_FILE (object);

  sit_gst_media_file_destroy_play (self);
  if (self->paintable)
    {
      g_signal_handlers_disconnect_by_func (self->paintable, sit_paintable_invalidate_size, self);
      g_signal_handlers_disconnect_by_func (self->paintable, sit_paintable_invalidate_contents, self);
      g_clear_object (&self->paintable);
    }

  G_OBJECT_CLASS (sit_gst_media_file_parent_class)->dispose (object);
}

static void
sit_gst_media_file_class_init (SitGstMediaFileClass *klass)
{
  SitMediaFileClass *file_class = SIT_MEDIA_FILE_CLASS (klass);
  SitMediaStreamClass *stream_class = SIT_MEDIA_STREAM_CLASS (klass);
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);

  loop_quark = g_quark_from_static_string ("sit-gst-loop");
  source_quark = g_quark_from_static_string ("sit-gst-source");

  gst_element_register (NULL, "SitGstBin", GST_RANK_PRIMARY, SIT_TYPE_GST_BIN);

  file_class->open = sit_gst_media_file_open;
  file_class->close = sit_gst_media_file_close;

  stream_class->play = sit_gst_media_file_play;
  stream_class->pause = sit_gst_media_file_pause;
  stream_class->seek = sit_gst_media_file_seek;
  stream_class->update_audio = sit_gst_media_file_update_audio;
  stream_class->realize = sit_gst_media_file_realize;
  stream_class->unrealize = sit_gst_media_file_unrealize;

  gobject_class->dispose = sit_gst_media_file_dispose;
}

static void
sit_gst_media_file_init (SitGstMediaFile *self)
{
  self->paintable = sit_gst_paintable_new ();
  g_signal_connect_swapped (self->paintable, "invalidate-size", G_CALLBACK (sit_paintable_invalidate_size), self);
  g_signal_connect_swapped (self->paintable, "invalidate-contents", G_CALLBACK (sit_paintable_invalidate_contents), self);
}
