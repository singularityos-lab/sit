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

#include "sitvideo.h"

#include "sitbinlayout.h"
#include "sitgraphicsoffload.h"
#include "siteventcontrollermotion.h"
#include "sitimage.h"
#include <glib/gi18n-lib.h>
#include "sitmediacontrols.h"
#include "sitmediafile.h"
#include "sitnative.h"
#include "sitpicture.h"
#include "sitrevealer.h"
#include "sitwidgetprivate.h"
#include "sitgestureclick.h"
#include "sitprivate.h"
#include "sittypebuiltins.h"

/**
 * SitVideo:
 *
 * Shows a `SitMediaStream` with media controls.
 *
 * <picture>
 *   <source srcset="video-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="An example SitVideo" src="video.png">
 * </picture>
 *
 * The controls are available separately as [class@Sit.MediaControls].
 * If you just want to display a video without controls, you can treat it
 * like any other paintable and for example put it into a [class@Sit.Picture].
 *
 * `SitVideo` aims to cover use cases such as previews, embedded animations,
 * etc. It supports autoplay, looping, and simple media controls. It does
 * not have support for video overlays, multichannel audio, device
 * selection, or input. If you are writing a full-fledged video player,
 * you may want to use the [iface@Gdk.Paintable] API and a media framework
 * such as Gstreamer directly.
 */

struct _SitVideo
{
  SitWidget parent_instance;

  GFile *file;
  SitMediaStream *media_stream;

  SitWidget *box;
  SitWidget *video_picture;
  SitWidget *overlay_icon;
  SitWidget *controls_revealer;
  SitWidget *controls;
  SitWidget *graphics_offload;
  guint controls_hide_source;
  guint cursor_hide_source;
  double last_x;
  double last_y;

  guint autoplay : 1;
  guint loop : 1;
  guint grabbed : 1;
  guint fullscreen : 1;
  guint cursor_hidden : 1;
};

enum
{
  PROP_0,
  PROP_AUTOPLAY,
  PROP_FILE,
  PROP_LOOP,
  PROP_MEDIA_STREAM,
  PROP_GRAPHICS_OFFLOAD,

  N_PROPS
};

G_DEFINE_TYPE (SitVideo, sit_video, SIT_TYPE_WIDGET)

static GParamSpec *properties[N_PROPS] = { NULL, };

static gboolean
sit_video_get_playing (SitVideo *self)
{
  if (self->media_stream != NULL)
    return sit_media_stream_get_playing (self->media_stream);

  return FALSE;
}

static gboolean
sit_video_hide_controls (gpointer data)
{
  SitVideo *self = data;

  if (sit_video_get_playing (self))
    sit_revealer_set_reveal_child (SIT_REVEALER (self->controls_revealer), FALSE);

  self->controls_hide_source = 0;

  return G_SOURCE_REMOVE;
}

static void
sit_video_reveal_controls (SitVideo *self)
{
  sit_revealer_set_reveal_child (SIT_REVEALER (self->controls_revealer), TRUE);
  if (self->controls_hide_source)
    g_source_remove (self->controls_hide_source);
  self->controls_hide_source = g_timeout_add (3 * 1000,
                                              sit_video_hide_controls,
                                              self);
  gdk_source_set_static_name_by_id (self->controls_hide_source, "[gtk] sit_video_hide_controls");
}

static gboolean
sit_video_hide_cursor (gpointer data)
{
  SitVideo *self = data;

  if (self->fullscreen && sit_video_get_playing (self) && !self->cursor_hidden)
    {
      sit_widget_set_cursor_from_name (SIT_WIDGET (self), "none");
      self->cursor_hidden = TRUE;
    }

  self->cursor_hide_source = 0;

  return G_SOURCE_REMOVE;
}

static void
sit_video_reveal_cursor (SitVideo *self)
{
  sit_widget_set_cursor (SIT_WIDGET (self), NULL);
  self->cursor_hidden = FALSE;
  if (self->cursor_hide_source)
    g_source_remove (self->cursor_hide_source);
  self->cursor_hide_source = g_timeout_add (3 * 1000,
                                            sit_video_hide_cursor,
                                            self);
  gdk_source_set_static_name_by_id (self->cursor_hide_source, "[gtk] sit_video_hide_cursor");
}

static void
sit_video_motion (SitEventControllerMotion *motion,
                  double                    x,
                  double                    y,
                  SitVideo                 *self)
{
  if (self->last_x == x && self->last_y == y)
    return;

  self->last_x = x;
  self->last_y = y;

  sit_video_reveal_cursor (self);
  sit_video_reveal_controls (self);
}

static void
sit_video_pressed (SitVideo *self)
{
  sit_video_reveal_controls (self);
}

static void
overlay_clicked_cb (SitGestureClick *gesture,
                    unsigned int     n_press,
                    double           x,
                    double           y,
                    gpointer         data)
{
  SitVideo *self = data;

  if (self->media_stream)
    sit_media_stream_set_playing (self->media_stream, !sit_media_stream_get_playing (self->media_stream));
}

static void
sit_video_realize (SitWidget *widget)
{
  SitVideo *self = SIT_VIDEO (widget);

  SIT_WIDGET_CLASS (sit_video_parent_class)->realize (widget);

  if (self->media_stream)
    {
      GdkSurface *surface;

      surface = sit_native_get_surface (sit_widget_get_native (widget));
      sit_media_stream_realize (self->media_stream, surface);
    }

  if (self->file)
    sit_media_file_set_file (SIT_MEDIA_FILE (self->media_stream), self->file);
}

static void
sit_video_unrealize (SitWidget *widget)
{
  SitVideo *self = SIT_VIDEO (widget);

  if (self->autoplay && self->media_stream)
    sit_media_stream_pause (self->media_stream);

  if (self->media_stream)
    {
      GdkSurface *surface;

      surface = sit_native_get_surface (sit_widget_get_native (widget));
      sit_media_stream_unrealize (self->media_stream, surface);
    }

  SIT_WIDGET_CLASS (sit_video_parent_class)->unrealize (widget);
}

static void
sit_video_map (SitWidget *widget)
{
  SitVideo *self = SIT_VIDEO (widget);

  SIT_WIDGET_CLASS (sit_video_parent_class)->map (widget);

  if (self->autoplay &&
      self->media_stream &&
      sit_media_stream_is_prepared (self->media_stream))
    sit_media_stream_play (self->media_stream);

  sit_video_reveal_cursor (SIT_VIDEO (widget));
}

static void
sit_video_unmap (SitWidget *widget)
{
  SitVideo *self = SIT_VIDEO (widget);

  if (self->controls_hide_source)
    {
      g_source_remove (self->controls_hide_source);
      self->controls_hide_source = 0;
      sit_revealer_set_reveal_child (SIT_REVEALER (self->controls_revealer), FALSE);
    }

  if (self->cursor_hide_source)
    {
      g_source_remove (self->cursor_hide_source);
      self->cursor_hide_source = 0;
      sit_widget_set_cursor (widget, NULL);
    }

  SIT_WIDGET_CLASS (sit_video_parent_class)->unmap (widget);
}

static void
sit_video_hide (SitWidget *widget)
{
  SitVideo *self = SIT_VIDEO (widget);

  if (self->autoplay && self->media_stream)
    sit_media_stream_pause (self->media_stream);

  SIT_WIDGET_CLASS (sit_video_parent_class)->hide (widget);
}

static void
sit_video_dispose (GObject *object)
{
  SitVideo *self = SIT_VIDEO (object);

  sit_video_set_media_stream (self, NULL);

  g_clear_pointer (&self->box, sit_widget_unparent);
  g_clear_object (&self->file);

  G_OBJECT_CLASS (sit_video_parent_class)->dispose (object);
}

static void
sit_video_get_property (GObject    *object,
                        guint       property_id,
                        GValue     *value,
                        GParamSpec *pspec)
{
  SitVideo *self = SIT_VIDEO (object);

  switch (property_id)
    {
    case PROP_AUTOPLAY:
      g_value_set_boolean (value, self->autoplay);
      break;

    case PROP_FILE:
      g_value_set_object (value, self->file);
      break;

    case PROP_LOOP:
      g_value_set_boolean (value, self->loop);
      break;

    case PROP_MEDIA_STREAM:
      g_value_set_object (value, self->media_stream);
      break;

    case PROP_GRAPHICS_OFFLOAD:
      g_value_set_enum (value, sit_video_get_graphics_offload (self));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
sit_video_set_property (GObject      *object,
                        guint         property_id,
                        const GValue *value,
                        GParamSpec   *pspec)
{
  SitVideo *self = SIT_VIDEO (object);

  switch (property_id)
    {
    case PROP_AUTOPLAY:
      sit_video_set_autoplay (self, g_value_get_boolean (value));
      break;

    case PROP_FILE:
      sit_video_set_file (self, g_value_get_object (value));
      break;

    case PROP_LOOP:
      sit_video_set_loop (self, g_value_get_boolean (value));
      break;

    case PROP_MEDIA_STREAM:
      sit_video_set_media_stream (self, g_value_get_object (value));
      break;

    case PROP_GRAPHICS_OFFLOAD:
      sit_video_set_graphics_offload (self, g_value_get_enum (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
fullscreen_changed (SitWindow  *window,
                    GParamSpec *pspec,
                    SitVideo   *self)
{
  self->fullscreen = sit_window_is_fullscreen (window);
}

static void
sit_video_root (SitWidget *widget)
{
  SIT_WIDGET_CLASS (sit_video_parent_class)->root (widget);

  g_signal_connect (sit_widget_get_root (widget), "notify::fullscreened",
                    G_CALLBACK (fullscreen_changed), widget);
}

static void
sit_video_unroot (SitWidget *widget)
{
  g_signal_handlers_disconnect_by_func (sit_widget_get_root (widget),
                                        fullscreen_changed, widget);

  SIT_WIDGET_CLASS (sit_video_parent_class)->unroot (widget);
}

static void
sit_video_class_init (SitVideoClass *klass)
{
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);

  widget_class->realize = sit_video_realize;
  widget_class->unrealize = sit_video_unrealize;
  widget_class->map = sit_video_map;
  widget_class->unmap = sit_video_unmap;
  widget_class->hide = sit_video_hide;
  widget_class->root = sit_video_root;
  widget_class->unroot = sit_video_unroot;

  gobject_class->dispose = sit_video_dispose;
  gobject_class->get_property = sit_video_get_property;
  gobject_class->set_property = sit_video_set_property;

  /**
   * SitVideo:autoplay:
   *
   * If the video should automatically begin playing.
   */
  properties[PROP_AUTOPLAY] =
    g_param_spec_boolean ("autoplay", NULL, NULL,
                          FALSE,
                          G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * SitVideo:file:
   *
   * The file played by this video if the video is playing a file.
   */
  properties[PROP_FILE] =
    g_param_spec_object ("file", NULL, NULL,
                         G_TYPE_FILE,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * SitVideo:loop:
   *
   * If new media files should be set to loop.
   */
  properties[PROP_LOOP] =
    g_param_spec_boolean ("loop", NULL, NULL,
                          FALSE,
                          G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * SitVideo:media-stream:
   *
   * The media-stream played
   */
  properties[PROP_MEDIA_STREAM] =
    g_param_spec_object ("media-stream", NULL, NULL,
                         SIT_TYPE_MEDIA_STREAM,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * SitVideo:graphics-offload:
   *
   * Whether to enable graphics offload.
   *
   * Since: 4.14
   */
  properties[PROP_GRAPHICS_OFFLOAD] =
    g_param_spec_enum ("graphics-offload", NULL, NULL,
                       SIT_TYPE_GRAPHICS_OFFLOAD_ENABLED,
                       SIT_GRAPHICS_OFFLOAD_DISABLED,
                       G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  g_object_class_install_properties (gobject_class, N_PROPS, properties);

  sit_widget_class_set_template_from_resource (widget_class, "/org/gtk/libgtk/ui/sitvideo.ui");
  sit_widget_class_bind_template_child (widget_class, SitVideo, box);
  sit_widget_class_bind_template_child (widget_class, SitVideo, video_picture);
  sit_widget_class_bind_template_child (widget_class, SitVideo, overlay_icon);
  sit_widget_class_bind_template_child (widget_class, SitVideo, controls);
  sit_widget_class_bind_template_child (widget_class, SitVideo, controls_revealer);
  sit_widget_class_bind_template_child (widget_class, SitVideo, graphics_offload);
  sit_widget_class_bind_template_callback (widget_class, sit_video_motion);
  sit_widget_class_bind_template_callback (widget_class, sit_video_pressed);
  sit_widget_class_bind_template_callback (widget_class, overlay_clicked_cb);

  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_BIN_LAYOUT);
  sit_widget_class_set_css_name (widget_class, I_("video"));
}

static void
sit_video_init (SitVideo *self)
{
  sit_widget_init_template (SIT_WIDGET (self));
}

/**
 * sit_video_new:
 *
 * Creates a new empty `SitVideo`.
 *
 * Returns: a new `SitVideo`
 */
SitWidget *
sit_video_new (void)
{
  return g_object_new (SIT_TYPE_VIDEO, NULL);
}

/**
 * sit_video_new_for_media_stream:
 * @stream: (nullable): a `SitMediaStream`
 *
 * Creates a `SitVideo` to play back the given @stream.
 *
 * Returns: a new `SitVideo`
 */
SitWidget *
sit_video_new_for_media_stream (SitMediaStream *stream)
{
  g_return_val_if_fail (stream == NULL || SIT_IS_MEDIA_STREAM (stream), NULL);

  return g_object_new (SIT_TYPE_VIDEO,
                       "media-stream", stream,
                       NULL);
}

/**
 * sit_video_new_for_file:
 * @file: (nullable): a `GFile`
 *
 * Creates a `SitVideo` to play back the given @file.
 *
 * Returns: a new `SitVideo`
 */
SitWidget *
sit_video_new_for_file (GFile *file)
{
  g_return_val_if_fail (file == NULL || G_IS_FILE (file), NULL);

  return g_object_new (SIT_TYPE_VIDEO,
                       "file", file,
                       NULL);
}

/**
 * sit_video_new_for_filename:
 * @filename: (nullable) (type filename): filename to play back
 *
 * Creates a `SitVideo` to play back the given @filename.
 *
 * This is a utility function that calls [ctor@Sit.Video.new_for_file],
 * See that function for details.
 *
 * Returns: a new `SitVideo`
 */
SitWidget *
sit_video_new_for_filename (const char *filename)
{
  SitWidget *result;
  GFile *file;

  if (filename)
    file = g_file_new_for_path (filename);
  else
    file = NULL;

  result = sit_video_new_for_file (file);

  if (file)
    g_object_unref (file);

  return result;
}

/**
 * sit_video_new_for_resource:
 * @resource_path: (nullable): resource path to play back
 *
 * Creates a `SitVideo` to play back the resource at the
 * given @resource_path.
 *
 * This is a utility function that calls [ctor@Sit.Video.new_for_file].
 *
 * Returns: a new `SitVideo`
 */
SitWidget *
sit_video_new_for_resource (const char *resource_path)
{
  SitWidget *result;
  GFile *file;

  if (resource_path)
    {
      char *uri, *escaped;

      escaped = g_uri_escape_string (resource_path,
                                     G_URI_RESERVED_CHARS_ALLOWED_IN_PATH, FALSE);
      uri = g_strconcat ("resource://", escaped, NULL);
      g_free (escaped);

      file = g_file_new_for_uri (uri);
      g_free (uri);
    }
  else
    {
      file = NULL;
    }

  result = sit_video_new_for_file (file);

  if (file)
    g_object_unref (file);

  return result;
}

/**
 * sit_video_get_media_stream:
 * @self: a `SitVideo`
 *
 * Gets the media stream managed by @self or %NULL if none.
 *
 * Returns: (nullable) (transfer none): The media stream managed by @self
 */
SitMediaStream *
sit_video_get_media_stream (SitVideo *self)
{
  g_return_val_if_fail (SIT_IS_VIDEO (self), NULL);

  return self->media_stream;
}

static void
sit_video_update_overlay_icon (SitVideo *self)
{
  const char *icon_name;
  const GError *error = NULL;

  if (self->media_stream == NULL)
    icon_name = "media-eject-symbolic";
  else if ((error = sit_media_stream_get_error (self->media_stream)))
    icon_name = "dialog-error-symbolic";
  else if (sit_media_stream_get_ended (self->media_stream))
    icon_name = "media-playlist-repeat-symbolic";
  else
    icon_name = "media-playback-start-symbolic";

  sit_image_set_from_icon_name (SIT_IMAGE (self->overlay_icon), icon_name);
  if (error)
    sit_widget_set_tooltip_text (self->overlay_icon, error->message);
  else
    sit_widget_set_tooltip_text (self->overlay_icon, NULL);
}

static void
sit_video_update_ended (SitVideo *self)
{
  sit_video_update_overlay_icon (self);
}

static void
sit_video_update_error (SitVideo *self)
{
  sit_video_update_overlay_icon (self);
}

static void
sit_video_update_playing (SitVideo *self)
{
  gboolean playing = sit_video_get_playing (self);

  sit_widget_set_visible (self->overlay_icon, !playing);
  sit_widget_set_cursor (SIT_WIDGET (self), NULL);
  self->cursor_hidden = FALSE;
}

static void
sit_video_update_all (SitVideo *self)
{
  sit_video_update_ended (self);
  sit_video_update_error (self);
  sit_video_update_playing (self);
}

static void
sit_video_notify_cb (SitMediaStream *stream,
                     GParamSpec     *pspec,
                     SitVideo       *self)
{
  if (g_str_equal (pspec->name, "ended"))
    sit_video_update_ended (self);
  if (g_str_equal (pspec->name, "error"))
    sit_video_update_error (self);
  if (g_str_equal (pspec->name, "playing"))
    sit_video_update_playing (self);
  if (g_str_equal (pspec->name, "prepared"))
    {
      if (self->autoplay &&
          sit_media_stream_is_prepared (stream) &&
          sit_widget_get_mapped (SIT_WIDGET (self)))
        sit_media_stream_play (stream);
    }
}

/**
 * sit_video_set_media_stream:
 * @self: a `SitVideo`
 * @stream: (nullable): The media stream to play or %NULL to unset
 *
 * Sets the media stream to be played back.
 *
 * @self will take full control of managing the media stream. If you
 * want to manage a media stream yourself, consider using a
 * [class@Sit.Picture] for display.
 *
 * If you want to display a file, consider using [method@Sit.Video.set_file]
 * instead.
 */
void
sit_video_set_media_stream (SitVideo       *self,
                            SitMediaStream *stream)
{
  g_return_if_fail (SIT_IS_VIDEO (self));
  g_return_if_fail (stream == NULL || SIT_IS_MEDIA_STREAM (stream));

  if (self->media_stream == stream)
    return;

  if (self->media_stream)
    {
      if (self->autoplay)
        sit_media_stream_pause (self->media_stream);
      g_signal_handlers_disconnect_by_func (self->media_stream,
                                            sit_video_notify_cb,
                                            self);
      if (sit_widget_get_realized (SIT_WIDGET (self)))
        {
          GdkSurface *surface;

          surface = sit_native_get_surface (sit_widget_get_native (SIT_WIDGET (self)));
          sit_media_stream_unrealize (self->media_stream, surface);
        }
      g_object_unref (self->media_stream);
      self->media_stream = NULL;
    }

  if (stream)
    {
      self->media_stream = g_object_ref (stream);
      sit_media_stream_set_loop (stream, self->loop);
      if (sit_widget_get_realized (SIT_WIDGET (self)))
        {
          GdkSurface *surface;

          surface = sit_native_get_surface (sit_widget_get_native (SIT_WIDGET (self)));
          sit_media_stream_realize (stream, surface);
        }
      g_signal_connect (self->media_stream,
                        "notify",
                        G_CALLBACK (sit_video_notify_cb),
                        self);
      if (self->autoplay &&
          sit_media_stream_is_prepared (stream) &&
          sit_widget_get_mapped (SIT_WIDGET (self)))
        sit_media_stream_play (stream);
    }

  sit_media_controls_set_media_stream (SIT_MEDIA_CONTROLS (self->controls), stream);
  sit_picture_set_paintable (SIT_PICTURE (self->video_picture), GDK_PAINTABLE (stream));

  sit_video_update_all (self);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_MEDIA_STREAM]);
}

/**
 * sit_video_get_file:
 * @self: a `SitVideo`
 *
 * Gets the file played by @self or %NULL if not playing back
 * a file.
 *
 * Returns: (nullable) (transfer none): The file played by @self
 */
GFile *
sit_video_get_file (SitVideo *self)
{
  g_return_val_if_fail (SIT_IS_VIDEO (self), NULL);

  return self->file;
}

/**
 * sit_video_set_file:
 * @self: a `SitVideo`
 * @file: (nullable): the file to play
 *
 * Makes @self play the given @file.
 */
void
sit_video_set_file (SitVideo *self,
                    GFile    *file)
{
  g_return_if_fail (SIT_IS_VIDEO (self));
  g_return_if_fail (file == NULL || G_IS_FILE (file));

  if (!g_set_object (&self->file, file))
    return;

  g_object_freeze_notify (G_OBJECT (self));

  if (file)
    {
      SitMediaStream *stream;

      stream = sit_media_file_new ();

      if (sit_widget_get_realized (SIT_WIDGET (self)))
        {
          GdkSurface *surface;

          surface = sit_native_get_surface (sit_widget_get_native (SIT_WIDGET (self)));
          sit_media_stream_realize (stream, surface);
          sit_media_file_set_file (SIT_MEDIA_FILE (stream), file);
        }
      sit_video_set_media_stream (self, stream);

      g_object_unref (stream);
    }
  else
    {
      sit_video_set_media_stream (self, NULL);
    }

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_FILE]);

  g_object_thaw_notify (G_OBJECT (self));
}

/**
 * sit_video_set_filename:
 * @self: a `SitVideo`
 * @filename: (type filename) (nullable): the filename to play
 *
 * Makes @self play the given @filename.
 *
 * This is a utility function that calls sit_video_set_file(),
 */
void
sit_video_set_filename (SitVideo   *self,
                        const char *filename)
{
  GFile *file;

  g_return_if_fail (SIT_IS_VIDEO (self));

  if (filename)
    file = g_file_new_for_path (filename);
  else
    file = NULL;

  sit_video_set_file (self, file);

  if (file)
    g_object_unref (file);
}

/**
 * sit_video_set_resource:
 * @self: a `SitVideo`
 * @resource_path: (nullable): the resource to set
 *
 * Makes @self play the resource at the given @resource_path.
 *
 * This is a utility function that calls [method@Sit.Video.set_file].
 */
void
sit_video_set_resource (SitVideo   *self,
                        const char *resource_path)
{
  GFile *file;

  g_return_if_fail (SIT_IS_VIDEO (self));

  if (resource_path)
    {
      char *uri, *escaped;

      escaped = g_uri_escape_string (resource_path,
                                     G_URI_RESERVED_CHARS_ALLOWED_IN_PATH, FALSE);
      uri = g_strconcat ("resource://", escaped, NULL);
      g_free (escaped);

      file = g_file_new_for_uri (uri);
      g_free (uri);
    }
  else
    {
      file = NULL;
    }

  sit_video_set_file (self, file);

  if (file)
    g_object_unref (file);
}

/**
 * sit_video_get_autoplay:
 * @self: a `SitVideo`
 *
 * Returns %TRUE if videos have been set to loop.
 *
 * Returns: %TRUE if streams should autoplay
 */
gboolean
sit_video_get_autoplay (SitVideo *self)
{
  g_return_val_if_fail (SIT_IS_VIDEO (self), FALSE);

  return self->autoplay;
}

/**
 * sit_video_set_autoplay:
 * @self: a `SitVideo`
 * @autoplay: whether media streams should autoplay
 *
 * Sets whether @self automatically starts playback when it
 * becomes visible or when a new file gets loaded.
 */
void
sit_video_set_autoplay (SitVideo *self,
                        gboolean  autoplay)
{
  g_return_if_fail (SIT_IS_VIDEO (self));

  if (self->autoplay == autoplay)
    return;

  self->autoplay = autoplay;

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_AUTOPLAY]);
}

/**
 * sit_video_get_loop:
 * @self: a `SitVideo`
 *
 * Returns %TRUE if videos have been set to loop.
 *
 * Returns: %TRUE if streams should loop
 */
gboolean
sit_video_get_loop (SitVideo *self)
{
  g_return_val_if_fail (SIT_IS_VIDEO (self), FALSE);

  return self->loop;
}

/**
 * sit_video_set_loop:
 * @self: a `SitVideo`
 * @loop: whether media streams should loop
 *
 * Sets whether new files loaded by @self should be set to loop.
 */
void
sit_video_set_loop (SitVideo *self,
                    gboolean  loop)
{
  g_return_if_fail (SIT_IS_VIDEO (self));

  if (self->loop == loop)
    return;

  self->loop = loop;

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_LOOP]);
}

/**
 * sit_video_get_graphics_offload:
 * @self: a `SitVideo`
 *
 * Returns whether graphics offload is enabled.
 *
 * See [class@Sit.GraphicsOffload] for more information on graphics offload.
 *
 * Returns: the graphics offload status
 *
 * Since: 4.14
 */
SitGraphicsOffloadEnabled
sit_video_get_graphics_offload (SitVideo *self)
{
  g_return_val_if_fail (SIT_IS_VIDEO (self), SIT_GRAPHICS_OFFLOAD_DISABLED);

  return sit_graphics_offload_get_enabled (SIT_GRAPHICS_OFFLOAD (self->graphics_offload));
}

/**
 * sit_video_set_graphics_offload:
 * @self: a `SitVideo`
 * @enabled: the new graphics offload status
 *
 * Sets whether to enable graphics offload.
 *
 * See [class@Sit.GraphicsOffload] for more information on graphics offload.
 *
 * Since: 4.14
 */
void
sit_video_set_graphics_offload (SitVideo                  *self,
                                SitGraphicsOffloadEnabled  enabled)
{
  g_return_if_fail (SIT_IS_VIDEO (self));

  if (sit_graphics_offload_get_enabled (SIT_GRAPHICS_OFFLOAD (self->graphics_offload)) == enabled)
    return;

  sit_graphics_offload_set_enabled (SIT_GRAPHICS_OFFLOAD (self->graphics_offload), enabled);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_GRAPHICS_OFFLOAD]);
}
