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

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <gdk/gdk.h>

G_BEGIN_DECLS

#define SIT_TYPE_MEDIA_STREAM             (sit_media_stream_get_type ())

GDK_AVAILABLE_IN_ALL
G_DECLARE_DERIVABLE_TYPE (SitMediaStream, sit_media_stream, SIT, MEDIA_STREAM, GObject)

struct _SitMediaStreamClass
{
  GObjectClass parent_class;

  gboolean              (* play)                                (SitMediaStream *self);
  void                  (* pause)                               (SitMediaStream *self);
  void                  (* seek)                                (SitMediaStream *self,
                                                                 gint64          timestamp);
  void                  (* update_audio)                        (SitMediaStream *self,
                                                                 gboolean        muted,
                                                                 double          volume);
  void                  (* realize)                             (SitMediaStream *self,
                                                                 GdkSurface      *surface);
  void                  (* unrealize)                           (SitMediaStream *self,
                                                                 GdkSurface      *surface);

  /* Padding for future expansion */
  void (*_sit_reserved1) (void);
  void (*_sit_reserved2) (void);
  void (*_sit_reserved3) (void);
  void (*_sit_reserved4) (void);
  void (*_sit_reserved5) (void);
  void (*_sit_reserved6) (void);
  void (*_sit_reserved7) (void);
  void (*_sit_reserved8) (void);
};

GDK_AVAILABLE_IN_ALL
gboolean                sit_media_stream_is_prepared            (SitMediaStream *self);
GDK_AVAILABLE_IN_ALL
const GError *          sit_media_stream_get_error              (SitMediaStream *self);
GDK_AVAILABLE_IN_ALL
gboolean                sit_media_stream_has_audio              (SitMediaStream *self);
GDK_AVAILABLE_IN_ALL
gboolean                sit_media_stream_has_video              (SitMediaStream *self);

GDK_AVAILABLE_IN_ALL
void                    sit_media_stream_play                   (SitMediaStream *self);
GDK_AVAILABLE_IN_ALL
void                    sit_media_stream_pause                  (SitMediaStream *self);
GDK_AVAILABLE_IN_ALL
gboolean                sit_media_stream_get_playing            (SitMediaStream *self);
GDK_AVAILABLE_IN_ALL
void                    sit_media_stream_set_playing            (SitMediaStream *self,
                                                                 gboolean        playing);
GDK_AVAILABLE_IN_ALL
gboolean                sit_media_stream_get_ended              (SitMediaStream *self);

GDK_AVAILABLE_IN_ALL
gint64                  sit_media_stream_get_timestamp          (SitMediaStream *self);
GDK_AVAILABLE_IN_ALL
gint64                  sit_media_stream_get_duration           (SitMediaStream *self);

GDK_AVAILABLE_IN_ALL
gboolean                sit_media_stream_is_seekable            (SitMediaStream *self);
GDK_AVAILABLE_IN_ALL
gboolean                sit_media_stream_is_seeking             (SitMediaStream *self);
GDK_AVAILABLE_IN_ALL
void                    sit_media_stream_seek                   (SitMediaStream *self,
                                                                 gint64          timestamp);
GDK_AVAILABLE_IN_ALL
gboolean                sit_media_stream_get_loop               (SitMediaStream *self);
GDK_AVAILABLE_IN_ALL
void                    sit_media_stream_set_loop               (SitMediaStream *self,
                                                                 gboolean        loop);
GDK_AVAILABLE_IN_ALL
gboolean                sit_media_stream_get_muted              (SitMediaStream *self);
GDK_AVAILABLE_IN_ALL
void                    sit_media_stream_set_muted              (SitMediaStream *self,
                                                                 gboolean        muted);
GDK_AVAILABLE_IN_ALL
double                  sit_media_stream_get_volume             (SitMediaStream *self);
GDK_AVAILABLE_IN_ALL
void                    sit_media_stream_set_volume             (SitMediaStream *self,
                                                                 double          volume);
GDK_AVAILABLE_IN_ALL
void                    sit_media_stream_realize                (SitMediaStream *self,
                                                                 GdkSurface      *surface);
GDK_AVAILABLE_IN_ALL
void                    sit_media_stream_unrealize              (SitMediaStream *self,
                                                                 GdkSurface      *surface);

/* for implementations only */
GDK_DEPRECATED_IN_4_4_FOR(sit_media_stream_stream_prepared)
void                    sit_media_stream_prepared               (SitMediaStream *self,
                                                                 gboolean        has_audio,
                                                                 gboolean        has_video,
                                                                 gboolean        seekable,
                                                                 gint64          duration);
GDK_DEPRECATED_IN_4_4_FOR(sit_media_stream_stream_unprepared)
void                    sit_media_stream_unprepared             (SitMediaStream *self);

GDK_AVAILABLE_IN_4_4
void                    sit_media_stream_stream_prepared        (SitMediaStream *self,
                                                                 gboolean        has_audio,
                                                                 gboolean        has_video,
                                                                 gboolean        seekable,
                                                                 gint64          duration);
GDK_AVAILABLE_IN_4_4
void                    sit_media_stream_stream_unprepared      (SitMediaStream *self);

GDK_AVAILABLE_IN_ALL
void                    sit_media_stream_update                 (SitMediaStream *self,
                                                                 gint64          timestamp);
GDK_DEPRECATED_IN_4_4_FOR(sit_media_stream_stream_ended)
void                    sit_media_stream_ended                  (SitMediaStream *self);
GDK_AVAILABLE_IN_4_4
void                    sit_media_stream_stream_ended           (SitMediaStream *self);
GDK_AVAILABLE_IN_ALL
void                    sit_media_stream_seek_success           (SitMediaStream *self);
GDK_AVAILABLE_IN_ALL
void                    sit_media_stream_seek_failed            (SitMediaStream *self);
GDK_AVAILABLE_IN_ALL
void                    sit_media_stream_gerror                 (SitMediaStream *self,
                                                                 GError         *error);
GDK_AVAILABLE_IN_ALL
void                    sit_media_stream_error                  (SitMediaStream *self,
                                                                 GQuark          domain,
                                                                 int             code,
                                                                 const char     *format,
                                                                 ...) G_GNUC_PRINTF (4, 5);
GDK_AVAILABLE_IN_ALL
void                    sit_media_stream_error_valist           (SitMediaStream *self,
                                                                 GQuark          domain,
                                                                 int             code,
                                                                 const char     *format,
                                                                 va_list         args) G_GNUC_PRINTF (4, 0);

G_END_DECLS

