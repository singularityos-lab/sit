/* Paintable/Media Stream
 *
 * SitPaintable is also used by the SitMediaStream class.
 *
 * This demo code turns the nuclear media_stream into the object
 * SIT uses for videos. This allows treating the icon like a
 * regular video, so we can for example attach controls to it.
 *
 * After all, what good is a media_stream if one cannot pause
 * it.
 */

#include <sit/sit.h>

#include "paintable.h"

static SitWidget *window = NULL;

/* First, add the boilerplate for the object itself.
 * This part would normally go in the header.
 */
#define SIT_TYPE_NUCLEAR_MEDIA_STREAM (sit_nuclear_media_stream_get_type ())
G_DECLARE_FINAL_TYPE (SitNuclearMediaStream, sit_nuclear_media_stream, SIT, NUCLEAR_MEDIA_STREAM, SitMediaStream)

/* Do a full rotation in 5 seconds.
 *
 * We do not save steps here but real timestamps.
 * SitMediaStream uses microseconds, so we will do so, too.
 */
#define DURATION (5 * G_USEC_PER_SEC)

/* Declare the struct. */
struct _SitNuclearMediaStream
{
  /* We now inherit from the media stream object. */
  SitMediaStream parent_instance;

  /* This variable stores the progress of our video.
   */
  gint64 progress;

  /* This variable stores the timestamp of the last
   * time we updated the progress variable when the
   * video is currently playing.
   * This is so that we can always accurately compute the
   * progress we've had, even if the timeout does not
   * exactly work.
   */
  gint64 last_time;

  /* This variable again holds the ID of the timer that 
   * updates our progress variable. Nothing changes about
   * how this works compared to the previous example.
   */
  guint source_id;
};

struct _SitNuclearMediaStreamClass
{
  GObjectClass parent_class;
};

/* SitMediaStream is a SitPaintable. So when we want to display video,
 * we have to implement the interface, just like in the animation example.
 */
static void
sit_nuclear_media_stream_snapshot (SitPaintable *paintable,
                                   SitSnapshotBase  *snapshot,
                                   double        width,
                                   double        height)
{
  SitNuclearMediaStream *nuclear = SIT_NUCLEAR_MEDIA_STREAM (paintable);

  /* We call the function from the previous example here. */
  sit_nuclear_snapshot (snapshot,
                        &(SitRGBA) { 0, 0, 0, 1 }, /* black */
                        &(SitRGBA) { 0.9, 0.75, 0.15, 1.0 }, /* yellow */
                        width, height,
                        360 * nuclear->progress / DURATION);
}

static SitPaintable *
sit_nuclear_media_stream_get_current_image (SitPaintable *paintable)
{
  SitNuclearMediaStream *nuclear = SIT_NUCLEAR_MEDIA_STREAM (paintable);

  /* Same thing as with the animation */
  return sit_nuclear_icon_new (360 * nuclear->progress / DURATION);
}

static SitPaintableFlags
sit_nuclear_media_stream_get_flags (SitPaintable *paintable)
{
  /* And same thing as with the animation over here, too. */
  return SIT_PAINTABLE_STATIC_SIZE;
}

static void
sit_nuclear_media_stream_paintable_init (SitPaintableInterface *iface)
{
  iface->snapshot = sit_nuclear_media_stream_snapshot;
  iface->get_current_image = sit_nuclear_media_stream_get_current_image;
  iface->get_flags = sit_nuclear_media_stream_get_flags;
}

/* This time, we inherit from SIT_TYPE_MEDIA_STREAM */
G_DEFINE_TYPE_WITH_CODE (SitNuclearMediaStream, sit_nuclear_media_stream, SIT_TYPE_MEDIA_STREAM,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_PAINTABLE,
                                                sit_nuclear_media_stream_paintable_init))

static gboolean
sit_nuclear_media_stream_step (gpointer data)
{
  SitNuclearMediaStream *nuclear = data;
  gint64 current_time;

  /* Compute the time that has elapsed since the last time we were called
   * and add it to our current progress.
   */
  current_time = g_source_get_time (g_main_current_source ());
  nuclear->progress += current_time - nuclear->last_time;

  /* Check if we've ended */
  if (nuclear->progress > DURATION)
    {
      if (sit_media_stream_get_loop (SIT_MEDIA_STREAM (nuclear)))
        {
          /* We're looping. So make the progress loop using modulo */
          nuclear->progress %= DURATION;
        }
      else
        {
          /* Just make sure we don't overflow */
          nuclear->progress = DURATION;
        }
    }

  /* Update the last time to the current timestamp. */
  nuclear->last_time = current_time;

  /* Update the timestamp of the media stream */
  sit_media_stream_update (SIT_MEDIA_STREAM (nuclear), nuclear->progress);

  /* We also need to invalidate our contents again.
   * After all, we are a video and not just an audio stream.
   */
  sit_paintable_invalidate_contents (SIT_PAINTABLE (nuclear));

  /* Now check if we have finished playing and if so,
   * tell the media stream. The media stream will then
   * call our pause function to pause the stream.
   */
  if (nuclear->progress >= DURATION)
    sit_media_stream_stream_ended (SIT_MEDIA_STREAM (nuclear));

  /* The timeout function is removed by the pause function,
   * so we can just always return this value.
   */
  return G_SOURCE_CONTINUE;
}

static gboolean
sit_nuclear_media_stream_play (SitMediaStream *stream)
{
  SitNuclearMediaStream *nuclear = SIT_NUCLEAR_MEDIA_STREAM (stream);

  /* If we're already at the end of the stream, we don't want
   * to start playing and exit early.
   */
  if (nuclear->progress >= DURATION)
    return FALSE;

  /* This time, we add the source only when we start playing.
   */
  nuclear->source_id = g_timeout_add (10,
                                      sit_nuclear_media_stream_step,
                                      nuclear);

  /* We also want to initialize our time, so that we can
   * do accurate updates.
   */
  nuclear->last_time = g_get_monotonic_time ();
  
  /* We successfully started playing, so we return TRUE here. */
  return TRUE;
}

static void
sit_nuclear_media_stream_pause (SitMediaStream *stream)
{
  SitNuclearMediaStream *nuclear = SIT_NUCLEAR_MEDIA_STREAM (stream);

  /* This function will be called when a playing stream
   * gets paused.
   * So we remove the updating source here and set it
   * back to 0 so that the finalize function doesn't try
   * to remove it again.
   */
  g_source_remove (nuclear->source_id);
  nuclear->source_id = 0;
  nuclear->last_time = 0;
}

static void
sit_nuclear_media_stream_seek (SitMediaStream *stream,
                               gint64          timestamp)
{
  SitNuclearMediaStream *nuclear = SIT_NUCLEAR_MEDIA_STREAM (stream);

  /* This is optional functionality for media streams,
   * but not being able to seek is kinda boring.
   * And it's trivial to implement, so let's go for it.
   */
  nuclear->progress = timestamp;

  /* Media streams are asynchronous, so seeking can take a while.
   * We however don't need that functionality, so we can just
   * report success.
   */
  sit_media_stream_seek_success (stream);

  /* We also have to update our timestamp and tell the
   * paintable interface about the seek
   */
  sit_media_stream_update (stream, nuclear->progress);
  sit_paintable_invalidate_contents (SIT_PAINTABLE (nuclear));
}

/* Again, we need to implement the finalize function.
 */
static void
sit_nuclear_media_stream_finalize (GObject *object)
{
  SitNuclearMediaStream *nuclear = SIT_NUCLEAR_MEDIA_STREAM (object);

  /* This time, we need to check if the source exists before
   * removing it as it only exists while we are playing.
   */
  if (nuclear->source_id > 0)
    g_source_remove (nuclear->source_id);

  /* Don't forget to chain up to the parent class' implementation
   * of the finalize function.
   */
  G_OBJECT_CLASS (sit_nuclear_media_stream_parent_class)->finalize (object);
}

/* In the class declaration, we need to implement the media stream */
static void
sit_nuclear_media_stream_class_init (SitNuclearMediaStreamClass *klass)
{
  SitMediaStreamClass *stream_class = SIT_MEDIA_STREAM_CLASS (klass);
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);

  stream_class->play = sit_nuclear_media_stream_play;
  stream_class->pause = sit_nuclear_media_stream_pause;
  stream_class->seek = sit_nuclear_media_stream_seek;

  gobject_class->finalize = sit_nuclear_media_stream_finalize;
}

static void
sit_nuclear_media_stream_init (SitNuclearMediaStream *nuclear)
{
  /* This time, we don't have to add a timer here, because media
   * streams start paused.
   *
   * However, media streams need to tell SIT once they are initialized,
   * so we do that here.
   */
  sit_media_stream_stream_prepared (SIT_MEDIA_STREAM (nuclear),
                                    FALSE,
                                    TRUE,
                                    TRUE,
                                    DURATION);
}

/* And finally, we add the simple constructor we declared in the header. */
SitMediaStream *
sit_nuclear_media_stream_new (void)
{
  return g_object_new (SIT_TYPE_NUCLEAR_MEDIA_STREAM, NULL);
}

SitWidget *
do_paintable_mediastream (SitWidget *do_widget)
{
  SitMediaStream *nuclear;
  SitWidget *video;

  if (!window)
    {
      window = sit_window_new ();
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (do_widget));
      sit_window_set_title (SIT_WINDOW (window), "Nuclear MediaStream");
      sit_window_set_default_size (SIT_WINDOW (window), 300, 200);
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      nuclear = sit_nuclear_media_stream_new ();
      sit_media_stream_set_loop (SIT_MEDIA_STREAM (nuclear), TRUE);

      video = sit_video_new_for_media_stream (nuclear);
      sit_window_set_child (SIT_WINDOW (window), video);

      g_object_unref (nuclear);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
