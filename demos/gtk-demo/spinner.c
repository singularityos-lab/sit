/* Spinner
 *
 * SitSpinner allows to show that background activity is on-going.
 */

#include <glib/gi18n.h>
#include <sit/sit.h>

static SitWidget *spinner_sensitive = NULL;
static SitWidget *spinner_unsensitive = NULL;

static void
on_play_clicked (SitButton *button, gpointer user_data)
{
  sit_spinner_start (SIT_SPINNER (spinner_sensitive));
  sit_spinner_start (SIT_SPINNER (spinner_unsensitive));
}

static void
on_stop_clicked (SitButton *button, gpointer user_data)
{
  sit_spinner_stop (SIT_SPINNER (spinner_sensitive));
  sit_spinner_stop (SIT_SPINNER (spinner_unsensitive));
}

SitWidget *
do_spinner (SitWidget *do_widget)
{
  static SitWidget *window = NULL;
  SitWidget *vbox;
  SitWidget *hbox;
  SitWidget *button;
  SitWidget *spinner;

  if (!window)
  {
    window = sit_window_new ();
    sit_window_set_transient_for (SIT_WINDOW (window), SIT_WINDOW (do_widget));
    sit_window_set_title (SIT_WINDOW (window), "Spinner");
    sit_window_set_resizable (SIT_WINDOW (window), FALSE);
    g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

    vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 10);
    sit_widget_set_margin_top (vbox, 5);
    sit_widget_set_margin_bottom (vbox, 5);
    sit_widget_set_margin_start (vbox, 5);
    sit_widget_set_margin_end (vbox, 5);

    sit_window_set_child (SIT_WINDOW (window), vbox);

    /* Sensitive */
    hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 5);
    spinner = sit_spinner_new ();
    sit_box_append (SIT_BOX (hbox), spinner);
    sit_box_append (SIT_BOX (hbox), sit_entry_new ());
    sit_box_append (SIT_BOX (vbox), hbox);
    spinner_sensitive = spinner;

    /* Disabled */
    hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 5);
    spinner = sit_spinner_new ();
    sit_box_append (SIT_BOX (hbox), spinner);
    sit_box_append (SIT_BOX (hbox), sit_entry_new ());
    sit_box_append (SIT_BOX (vbox), hbox);
    spinner_unsensitive = spinner;
    sit_widget_set_sensitive (hbox, FALSE);

    button = sit_button_new_with_label (_("Play"));
    g_signal_connect (G_OBJECT (button), "clicked",
                      G_CALLBACK (on_play_clicked), spinner);
    sit_box_append (SIT_BOX (vbox), button);

    button = sit_button_new_with_label (_("Stop"));
    g_signal_connect (G_OBJECT (button), "clicked",
                      G_CALLBACK (on_stop_clicked), spinner);
    sit_box_append (SIT_BOX (vbox), button);

    /* Start by default to test for:
     * https://bugzilla.gnome.org/show_bug.cgi?id=598496 */
    on_play_clicked (NULL, NULL);
  }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
