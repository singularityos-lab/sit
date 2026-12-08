#include <sit/sit.h>

static void
ended (GObject *object)
{
  g_object_unref (object);
}

static void
play (const char *name)
{
  char *path;
  SitMediaStream *stream;

  path = g_build_filename ("tests", name, NULL);

  stream = sit_media_file_new_for_filename (path);
  sit_media_stream_set_volume (stream, 1.0);

  sit_media_stream_play (stream);

  g_signal_connect (stream, "notify::ended", G_CALLBACK (ended), NULL);

  g_free (path);
}

static void
enter (SitButton *button)
{
  play ("service-login.oga");
}

static void
leave (SitButton *button)
{
  play ("service-logout.oga");
}

int main (int argc, char *argv[])
{
  SitWidget *window;
  SitWidget *box;
  SitWidget *button;

  sit_init ();

  window = sit_window_new ();

  box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 10);
  sit_widget_set_halign (box, SIT_ALIGN_CENTER);
  sit_widget_set_valign (box, SIT_ALIGN_CENTER);
  sit_window_set_child (SIT_WINDOW (window), box);

  button = sit_button_new_with_label ("Α");
  g_signal_connect (button, "clicked", G_CALLBACK (enter), NULL);
  sit_box_append (SIT_BOX (box), button);

  button = sit_button_new_with_label ("Ω");
  g_signal_connect (button, "clicked", G_CALLBACK (leave), NULL);
  sit_box_append (SIT_BOX (box), button);

  sit_window_present (SIT_WINDOW (window));

  while (1)
    g_main_context_iteration (NULL, FALSE);

  return 0;
}
