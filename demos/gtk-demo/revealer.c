/* Revealer
 *
 * SitRevealer is a container that animates showing and hiding
 * of its sole child with nice transitions.
 */

#include <sit/sit.h>

static int count = 0;
static guint timeout = 0;

static void
change_direction (SitRevealer *revealer)
{
  if (sit_widget_get_mapped (SIT_WIDGET (revealer)))
    {
      gboolean revealed;

      revealed = sit_revealer_get_child_revealed (revealer);
      sit_revealer_set_reveal_child (revealer, !revealed);
    }
}

static gboolean
reveal_one (gpointer data)
{
  SitWidget *window = data;
  char *name;
  SitRevealer *revealer;

  name = g_strdup_printf ("revealer%d", count);
  revealer = SIT_REVEALER (g_object_get_data (G_OBJECT (window), name));
  g_free (name);

  sit_revealer_set_reveal_child (revealer, TRUE);

  g_signal_connect (revealer, "notify::child-revealed",
                    G_CALLBACK (change_direction), NULL);
  count++;

  if (count >= 9)
    {
      timeout = 0;
      return FALSE;
    }
  else
    return TRUE;
}

static SitWidget *window = NULL;

static void
on_destroy (gpointer data)
{
  window = NULL;
  if (timeout != 0)
    {
      g_source_remove (timeout);
      timeout = 0;
    }

}

SitWidget *
do_revealer (SitWidget *do_widget)
{
  if (!window)
    {
      SitBuilder *builder;
      int i;

      builder = sit_builder_new_from_resource ("/revealer/revealer.ui");
      window = SIT_WIDGET (sit_builder_get_object (builder, "window"));
      for (i = 0; i < 10; i++)
        {
          char *name = g_strdup_printf ("revealer%d", i);
          SitWidget *revealer = SIT_WIDGET (sit_builder_get_object (builder, name));
          g_object_set_data (G_OBJECT (window), name, revealer);
          g_free (name);
        }
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (do_widget));
      g_signal_connect (window, "destroy",
                        G_CALLBACK (on_destroy), NULL);

      g_object_unref (builder);
    }

  if (!sit_widget_get_visible (window))
    {
      count = 0;
      timeout = g_timeout_add (690, reveal_one, window);
      sit_widget_set_visible (window, TRUE);
    }
  else
    {
      sit_window_destroy (SIT_WINDOW (window));
    }


  return window;
}
