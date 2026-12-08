/* Links
 *
 * SitLabel can show hyperlinks. The default action is to call
 * sit_show_uri() on their URI, but it is possible to override
 * this with a custom handler.
 */

#include <sit/sit.h>

static gboolean
activate_link (SitWidget  *label,
               const char *uri,
               gpointer    data)
{
  if (g_strcmp0 (uri, "keynav") == 0)
    {
      SitAlertDialog *dialog;

      dialog = sit_alert_dialog_new ("Keyboard navigation");
      sit_alert_dialog_set_detail (dialog,
                                   "The term ‘keynav’ is a shorthand for "
                                   "keyboard navigation and refers to the process of using "
                                   "a program (exclusively) via keyboard input.");
      sit_alert_dialog_show (dialog, SIT_WINDOW (sit_widget_get_root (label)));
      g_object_unref (dialog);

      return TRUE;
    }

  return FALSE;
}

SitWidget *
do_links (SitWidget *do_widget)
{
  static SitWidget *window = NULL;
  SitWidget *label;

  if (!window)
    {
      window = sit_window_new ();
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (do_widget));
      sit_window_set_title (SIT_WINDOW (window), "Links");
      sit_window_set_resizable (SIT_WINDOW (window), FALSE);
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      label = sit_label_new ("Some <a href=\"http://en.wikipedia.org/wiki/Text\""
                             "title=\"plain text\">text</a> may be marked up "
                             "as hyperlinks, which can be clicked "
                             "or activated via <a href=\"keynav\">keynav</a> "
                             "and they work fine with other markup, like when "
                             "linking to <a href=\"http://www.flathub.org/\"><b>"
                             "<span letter_spacing=\"1024\" underline=\"none\" color=\"pink\" background=\"darkslategray\">Flathub</span>"
                             "</b></a>.");
      sit_label_set_use_markup (SIT_LABEL (label), TRUE);
      sit_label_set_max_width_chars (SIT_LABEL (label), 40);
      sit_label_set_wrap (SIT_LABEL (label), TRUE);
      sit_label_set_wrap_mode (SIT_LABEL (label), PANGO_WRAP_WORD);
      g_signal_connect (label, "activate-link", G_CALLBACK (activate_link), NULL);
      sit_widget_set_margin_start (label, 20);
      sit_widget_set_margin_end (label, 20);
      sit_widget_set_margin_top (label, 20);
      sit_widget_set_margin_bottom (label, 20);
      sit_window_set_child (SIT_WINDOW (window), label);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
