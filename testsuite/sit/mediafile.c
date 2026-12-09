#include <sit/sit.h>

static void
test_audio (void)
{
  SitMediaFile *file;
  SitMediaStream *stream;

  file = SIT_MEDIA_FILE (sit_media_file_new ());
  stream = SIT_MEDIA_STREAM (file);
  g_assert_false (sit_media_stream_get_muted (stream));
  g_assert_cmpfloat (sit_media_stream_get_volume (stream), ==, 1.0);

  sit_media_stream_set_muted (stream, TRUE);
  sit_media_stream_set_volume (stream, 0.25);
  g_assert_true (sit_media_stream_get_muted (stream));
  g_assert_cmpfloat (sit_media_stream_get_volume (stream), ==, 0.25);

  sit_media_stream_set_muted (stream, FALSE);
  g_assert_false (sit_media_stream_get_muted (stream));
  g_assert_cmpfloat (sit_media_stream_get_volume (stream), ==, 0.25);
  g_object_unref (file);
}

static void
test_audio_construction (void)
{
  SitMediaFile *file;
  SitMediaFile *configured;

  file = SIT_MEDIA_FILE (sit_media_file_new ());
  configured = g_object_new (G_OBJECT_TYPE (file),
                             "muted", TRUE,
                             "volume", 0.75,
                             NULL);
  g_assert_true (sit_media_stream_get_muted (SIT_MEDIA_STREAM (configured)));
  g_assert_cmpfloat (sit_media_stream_get_volume (SIT_MEDIA_STREAM (configured)), ==, 0.75);
  g_object_unref (configured);
  g_object_unref (file);
}

static void
test_audio_clamp (void)
{
  SitMediaFile *file;
  SitMediaStream *stream;

  file = SIT_MEDIA_FILE (sit_media_file_new ());
  stream = SIT_MEDIA_STREAM (file);
  sit_media_stream_set_volume (stream, -1.0);
  g_assert_cmpfloat (sit_media_stream_get_volume (stream), ==, 0.0);
  sit_media_stream_set_volume (stream, 2.0);
  g_assert_cmpfloat (sit_media_stream_get_volume (stream), ==, 1.0);
  g_object_unref (file);
}

int
main (int argc, char *argv[])
{
  sit_test_init (&argc, &argv, NULL);

  g_test_add_func ("/mediafile/audio", test_audio);
  g_test_add_func ("/mediafile/audio-construction", test_audio_construction);
  g_test_add_func ("/mediafile/audio-clamp", test_audio_clamp);

  return g_test_run ();
}
