#include <sit/sit.h>

static void
launched_cb (GObject *source,
             GAsyncResult *result,
             gpointer data)
{
  SitFileLauncher *launcher = SIT_FILE_LAUNCHER (source);
  GError *error = NULL;

  if (!sit_file_launcher_launch_finish (launcher, result, &error))
    {
      g_print ("Launching failed: %s\n", error->message);
      g_error_free (error);
    }
}

int
main (int argc, char *argv[])
{
  SitWidget *window;
  SitFileLauncher *launcher;

  sit_init ();

  window = sit_window_new ();

  launcher = sit_file_launcher_new (NULL);

  sit_window_present (SIT_WINDOW (window));

  for (int i = 1; i < argc; i++)
    {
      GFile *file = g_file_new_for_commandline_arg (argv[i]);

      g_print ("launching %s\n", argv[i]);

      sit_file_launcher_set_file (launcher, file);
      sit_file_launcher_launch (launcher, SIT_WINDOW (window), NULL, launched_cb, NULL);
      g_object_unref (file);
    }

  while (g_list_model_get_n_items (sit_window_get_toplevels ()) > 0)
    g_main_context_iteration (NULL, FALSE);

  return 0;
}
