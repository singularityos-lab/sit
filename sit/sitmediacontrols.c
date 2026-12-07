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

#include "sitmediacontrols.h"

#include "sitadjustment.h"
#include "sitbutton.h"
#include <glib/gi18n-lib.h>
#include "sitlabel.h"
#include "sitwidgetprivate.h"
#include "sitprivate.h"

/**
 * SitMediaControls:
 *
 * Shows controls for video playback.
 *
 * <picture>
 *   <source srcset="media-controls-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="An example SitMediaControls" src="media-controls.png">
 * </picture>
 *
 * Usually, `SitMediaControls` is used as part of [class@Sit.Video].
 */

struct _SitMediaControls
{
  SitWidget parent_instance;

  SitMediaStream *stream;

  SitAdjustment *time_adjustment;
  SitAdjustment *volume_adjustment;
  SitWidget *box;
  SitWidget *play_button;
  SitWidget *time_box;
  SitWidget *time_label;
  SitWidget *seek_scale;
  SitWidget *duration_label;
  SitWidget *volume_button;
};

enum
{
  PROP_0,
  PROP_MEDIA_STREAM,

  N_PROPS
};

G_DEFINE_TYPE (SitMediaControls, sit_media_controls, SIT_TYPE_WIDGET)

static GParamSpec *properties[N_PROPS] = { NULL, };

/* FIXME: Remove
 * See https://bugzilla.gnome.org/show_bug.cgi?id=679850 */
static char *
totem_time_to_string (gint64   usecs,
		      gboolean remaining,
		      gboolean force_hour)
{
	int sec, min, hour, _time;

	_time = (int) (usecs / G_USEC_PER_SEC);
	/* When calculating the remaining time,
	 * we want to make sure that:
	 * current time + time remaining = total run time */
	if (remaining)
		_time++;

	sec = _time % 60;
	_time = _time - sec;
	min = (_time % (60*60)) / 60;
	_time = _time - (min * 60);
	hour = _time / (60*60);

	if (hour > 0 || force_hour) {
		if (!remaining) {
			/* hour:minutes:seconds */
			/* Translators: This is a time format, like "9:05:02" for 9
			 * hours, 5 minutes, and 2 seconds. You may change ":" to
			 * the separator that your locale uses or use "%Id" instead
			 * of "%d" if your locale uses localized digits.
			 */
			return g_strdup_printf (C_("long time format", "%d:%02d:%02d"), hour, min, sec);
		} else {
			/* -hour:minutes:seconds */
			/* Translators: This is a time format, like "-9:05:02" for 9
			 * hours, 5 minutes, and 2 seconds playback remaining. You may
			 * change ":" to the separator that your locale uses or use
			 * "%Id" instead of "%d" if your locale uses localized digits.
			 */
			return g_strdup_printf (C_("long time format", "-%d:%02d:%02d"), hour, min, sec);
		}
	}

	if (remaining) {
		/* -minutes:seconds */
		/* Translators: This is a time format, like "-5:02" for 5
		 * minutes and 2 seconds playback remaining. You may change
		 * ":" to the separator that your locale uses or use "%Id"
		 * instead of "%d" if your locale uses localized digits.
		 */
		return g_strdup_printf (C_("short time format", "-%d:%02d"), min, sec);
	}

	/* minutes:seconds */
	/* Translators: This is a time format, like "5:02" for 5
	 * minutes and 2 seconds. You may change ":" to the
	 * separator that your locale uses or use "%Id" instead of
	 * "%d" if your locale uses localized digits.
	 */
	return g_strdup_printf (C_("short time format", "%d:%02d"), min, sec);
}

static void
time_adjustment_changed (SitAdjustment    *adjustment,
                         SitMediaControls *controls)
{
  if (controls->stream == NULL)
    return;

  /* We just updated the adjustment and it's correct now */
  if (sit_adjustment_get_value (adjustment) == (double) sit_media_stream_get_timestamp (controls->stream) / G_USEC_PER_SEC)
    return;

  sit_media_stream_seek (controls->stream,
                         sit_adjustment_get_value (adjustment) * G_USEC_PER_SEC + 0.5);
}

static void
volume_adjustment_changed (SitAdjustment    *adjustment,
                           SitMediaControls *controls)
{
  if (controls->stream == NULL)
    return;

  /* We just updated the adjustment and it's correct now */
  if (sit_adjustment_get_value (adjustment) == sit_media_stream_get_volume (controls->stream))
    return;

  sit_media_stream_set_muted (controls->stream, sit_adjustment_get_value (adjustment) == 0.0);
  sit_media_stream_set_volume (controls->stream, sit_adjustment_get_value (adjustment));
}

static void
play_button_clicked (SitWidget        *button,
                     SitMediaControls *controls)
{
  if (controls->stream == NULL)
    return;

  sit_media_stream_set_playing (controls->stream,
                                !sit_media_stream_get_playing (controls->stream));
}

static void
sit_media_controls_measure (SitWidget      *widget,
                            SitOrientation  orientation,
                            int             for_size,
                            int            *minimum,
                            int            *natural,
                            int            *minimum_baseline,
                            int            *natural_baseline)
{
  SitMediaControls *controls = SIT_MEDIA_CONTROLS (widget);

  sit_widget_measure (controls->box,
                      orientation,
                      for_size,
                      minimum, natural,
                      minimum_baseline, natural_baseline);
}

static void
sit_media_controls_size_allocate (SitWidget *widget,
                                  int        width,
                                  int        height,
                                  int        baseline)
{
  SitMediaControls *controls = SIT_MEDIA_CONTROLS (widget);

  sit_widget_size_allocate (controls->box,
                            &(SitAllocation) {
                              0, 0,
                              width, height
                            }, baseline);
}

static void
sit_media_controls_dispose (GObject *object)
{
  SitMediaControls *controls = SIT_MEDIA_CONTROLS (object);

  sit_media_controls_set_media_stream (controls, NULL);

  sit_widget_dispose_template (SIT_WIDGET (object), SIT_TYPE_MEDIA_CONTROLS);

  G_OBJECT_CLASS (sit_media_controls_parent_class)->dispose (object);
}

static void
sit_media_controls_get_property (GObject    *object,
                                 guint       property_id,
                                 GValue     *value,
                                 GParamSpec *pspec)
{
  SitMediaControls *controls = SIT_MEDIA_CONTROLS (object);

  switch (property_id)
    {
    case PROP_MEDIA_STREAM:
      g_value_set_object (value, controls->stream);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
sit_media_controls_set_property (GObject      *object,
                                 guint         property_id,
                                 const GValue *value,
                                 GParamSpec   *pspec)
{
  SitMediaControls *controls = SIT_MEDIA_CONTROLS (object);

  switch (property_id)
    {
    case PROP_MEDIA_STREAM:
      sit_media_controls_set_media_stream (controls, g_value_get_object (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
sit_media_controls_class_init (SitMediaControlsClass *klass)
{
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);

  widget_class->measure = sit_media_controls_measure;
  widget_class->size_allocate = sit_media_controls_size_allocate;

  gobject_class->dispose = sit_media_controls_dispose;
  gobject_class->get_property = sit_media_controls_get_property;
  gobject_class->set_property = sit_media_controls_set_property;

  /**
   * SitMediaControls:media-stream:
   *
   * The media-stream managed by this object or %NULL if none.
   */
  properties[PROP_MEDIA_STREAM] =
    g_param_spec_object ("media-stream", NULL, NULL,
                         SIT_TYPE_MEDIA_STREAM,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  g_object_class_install_properties (gobject_class, N_PROPS, properties);

  sit_widget_class_set_template_from_resource (widget_class, "/org/gtk/libgtk/ui/sitmediacontrols.ui");
  sit_widget_class_bind_template_child (widget_class, SitMediaControls, time_adjustment);
  sit_widget_class_bind_template_child (widget_class, SitMediaControls, volume_adjustment);
  sit_widget_class_bind_template_child (widget_class, SitMediaControls, box);
  sit_widget_class_bind_template_child (widget_class, SitMediaControls, play_button);
  sit_widget_class_bind_template_child (widget_class, SitMediaControls, time_box);
  sit_widget_class_bind_template_child (widget_class, SitMediaControls, time_label);
  sit_widget_class_bind_template_child (widget_class, SitMediaControls, seek_scale);
  sit_widget_class_bind_template_child (widget_class, SitMediaControls, duration_label);
  sit_widget_class_bind_template_child (widget_class, SitMediaControls, volume_button);

  sit_widget_class_bind_template_callback (widget_class, play_button_clicked);
  sit_widget_class_bind_template_callback (widget_class, time_adjustment_changed);
  sit_widget_class_bind_template_callback (widget_class, volume_adjustment_changed);

  sit_widget_class_set_css_name (widget_class, I_("controls"));
}

static void
sit_media_controls_init (SitMediaControls *controls)
{
  sit_widget_init_template (SIT_WIDGET (controls));
}

/**
 * sit_media_controls_new:
 * @stream: (nullable) (transfer none): a `SitMediaStream` to manage
 *
 * Creates a new `SitMediaControls` managing the @stream passed to it.
 *
 * Returns: a new `SitMediaControls`
 */
SitWidget *
sit_media_controls_new (SitMediaStream *stream)
{
  return g_object_new (SIT_TYPE_MEDIA_CONTROLS,
                       "media-stream", stream,
                       NULL);
}

/**
 * sit_media_controls_get_media_stream:
 * @controls: a `SitMediaControls`
 *
 * Gets the media stream managed by @controls or %NULL if none.
 *
 * Returns: (nullable) (transfer none): The media stream managed by @controls
 */
SitMediaStream *
sit_media_controls_get_media_stream (SitMediaControls *controls)
{
  g_return_val_if_fail (SIT_IS_MEDIA_CONTROLS (controls), NULL);

  return controls->stream;
}

static void
update_timestamp (SitMediaControls *controls)
{
  gint64 timestamp, duration;
  char *time_string;

  if (controls->stream)
    {
      timestamp = sit_media_stream_get_timestamp (controls->stream);
      duration = sit_media_stream_get_duration (controls->stream);
    }
  else
    {
      timestamp = 0;
      duration = 0;
    }

  time_string = totem_time_to_string (timestamp, FALSE, FALSE);
  sit_label_set_text (SIT_LABEL (controls->time_label), time_string);
  g_free (time_string);

  if (duration > 0)
    {
      time_string = totem_time_to_string (duration > timestamp ? duration - timestamp : 0, TRUE, FALSE);
      sit_label_set_text (SIT_LABEL (controls->duration_label), time_string);
      g_free (time_string);

      sit_adjustment_set_value (controls->time_adjustment, (double) timestamp / G_USEC_PER_SEC);
    }
}

static void
update_duration (SitMediaControls *controls)
{
  gint64 timestamp, duration;
  char *time_string;

  if (controls->stream)
    {
      timestamp = sit_media_stream_get_timestamp (controls->stream);
      duration = sit_media_stream_get_duration (controls->stream);
    }
  else
    {
      timestamp = 0;
      duration = 0;
    }

  time_string = totem_time_to_string (duration > timestamp ? duration - timestamp : 0, TRUE, FALSE);
  sit_label_set_text (SIT_LABEL (controls->duration_label), time_string);
  sit_widget_set_visible (controls->duration_label, duration > 0);
  g_free (time_string);

  sit_adjustment_set_upper (controls->time_adjustment,
                            sit_adjustment_get_page_size (controls->time_adjustment)
                            + (double) duration / G_USEC_PER_SEC);
  sit_adjustment_set_value (controls->time_adjustment, (double) timestamp / G_USEC_PER_SEC);
}

static void
update_playing (SitMediaControls *controls)
{
  gboolean playing;
  const char *icon_name;
  const char *tooltip_text;

  if (controls->stream)
    playing = sit_media_stream_get_playing (controls->stream);
  else
    playing = FALSE;

  if (playing)
    {
      icon_name = "media-playback-pause-symbolic";
      tooltip_text = C_("media controls tooltip", "Stop");
    }
  else
    {
      icon_name = "media-playback-start-symbolic";
      tooltip_text = C_("media controls tooltip", "Play");
    }

  sit_button_set_icon_name (SIT_BUTTON (controls->play_button), icon_name);
  sit_widget_set_tooltip_text (controls->play_button, tooltip_text);
}

static void
update_seekable (SitMediaControls *controls)
{
  gboolean seekable;

  if (controls->stream)
    seekable = sit_media_stream_is_seekable (controls->stream);
  else
    seekable = FALSE;

  sit_widget_set_sensitive (controls->seek_scale, seekable);
}

static void
update_volume (SitMediaControls *controls)
{
  double volume;

  if (controls->stream == NULL)
    volume = 1.0;
  else if (sit_media_stream_get_muted (controls->stream))
    volume = 0.0;
  else
    volume = sit_media_stream_get_volume (controls->stream);

  sit_adjustment_set_value (controls->volume_adjustment, volume);

  sit_widget_set_sensitive (controls->volume_button,
                            controls->stream == NULL ||
                            sit_media_stream_has_audio (controls->stream));
}

static void
update_all (SitMediaControls *controls)
{
  update_timestamp (controls);
  update_duration (controls);
  update_playing (controls);
  update_seekable (controls);
  update_volume (controls);
}

static void
sit_media_controls_notify_cb (SitMediaStream   *stream,
                              GParamSpec       *pspec,
                              SitMediaControls *controls)
{
  if (g_str_equal (pspec->name, "timestamp"))
    update_timestamp (controls);
  else if (g_str_equal (pspec->name, "duration"))
    update_duration (controls);
  else if (g_str_equal (pspec->name, "playing"))
    update_playing (controls);
  else if (g_str_equal (pspec->name, "seekable"))
    update_seekable (controls);
  else if (g_str_equal (pspec->name, "muted"))
    update_volume (controls);
  else if (g_str_equal (pspec->name, "volume"))
    update_volume (controls);
  else if (g_str_equal (pspec->name, "has-audio"))
    update_volume (controls);
}

/**
 * sit_media_controls_set_media_stream:
 * @controls: a `SitMediaControls` widget
 * @stream: (nullable):  a `SitMediaStream`
 *
 * Sets the stream that is controlled by @controls.
 */
void
sit_media_controls_set_media_stream (SitMediaControls *controls,
                                     SitMediaStream   *stream)
{
  g_return_if_fail (SIT_IS_MEDIA_CONTROLS (controls));
  g_return_if_fail (stream == NULL || SIT_IS_MEDIA_STREAM (stream));

  if (controls->stream == stream)
    return;

  if (controls->stream)
    {
      g_signal_handlers_disconnect_by_func (controls->stream,
                                            sit_media_controls_notify_cb,
                                            controls);
      g_object_unref (controls->stream);
      controls->stream = NULL;
    }

  if (stream)
    {
      controls->stream = g_object_ref (stream);
      g_signal_connect (controls->stream,
                        "notify",
                        G_CALLBACK (sit_media_controls_notify_cb),
                        controls);
    }

  update_all (controls);
  sit_widget_set_sensitive (controls->box, stream != NULL);

  g_object_notify_by_pspec (G_OBJECT (controls), properties[PROP_MEDIA_STREAM]);
}
