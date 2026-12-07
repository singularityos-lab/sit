/* Entry/Password Entry
 *
 * SitPasswordEntry provides common functionality of
 * entries that are used to enter passwords and other
 * secrets.
 *
 * It will display a warning if CapsLock is on, and it
 * can optionally provide a way to see the text.
 */

#include <glib/gi18n.h>
#include <sit/sit.h>


static SitWidget *entry;
static SitWidget *entry2;
static SitWidget *button;

static void
update_button (GObject    *object,
               GParamSpec *pspec,
               gpointer    data)
{
  const char *text = sit_editable_get_text (SIT_EDITABLE (entry));
  const char *text2 = sit_editable_get_text (SIT_EDITABLE (entry2));

  sit_widget_set_sensitive (button,
                            text[0] != '\0' && g_str_equal (text, text2));
}

static void
button_pressed (SitButton *widget,
                SitWidget *window)
{
  sit_window_destroy (SIT_WINDOW (window));
}

SitWidget *
do_password_entry (SitWidget *do_widget)
{
  static SitWidget *window = NULL;
  SitWidget *box;
  SitWidget *header;

  if (!window)
    {
      window = sit_window_new ();
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (do_widget));
      header = sit_header_bar_new ();
      sit_header_bar_set_show_title_buttons (SIT_HEADER_BAR (header), FALSE);
      sit_window_set_titlebar (SIT_WINDOW (window), header);
      sit_window_set_title (SIT_WINDOW (window), "Choose a Password");
      sit_window_set_resizable (SIT_WINDOW (window), FALSE);
      sit_window_set_deletable (SIT_WINDOW (window), FALSE);
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      box = sit_box_new (SIT_ORIENTATION_VERTICAL, 6);
      sit_widget_set_margin_start (box, 18);
      sit_widget_set_margin_end (box, 18);
      sit_widget_set_margin_top (box, 18);
      sit_widget_set_margin_bottom (box, 18);
      sit_window_set_child (SIT_WINDOW (window), box);

      entry = sit_password_entry_new ();
      sit_password_entry_set_show_peek_icon (SIT_PASSWORD_ENTRY (entry), TRUE);
      g_object_set (entry,
                    "placeholder-text", "Password",
                    "activates-default", TRUE,
                    NULL);
      sit_accessible_update_property (SIT_ACCESSIBLE (entry),
                                      SIT_ACCESSIBLE_PROPERTY_LABEL, "Password",
                                      -1);
      g_signal_connect (entry, "notify::text", G_CALLBACK (update_button), NULL);
      sit_box_append (SIT_BOX (box), entry);

      entry2 = sit_password_entry_new ();
      sit_password_entry_set_show_peek_icon (SIT_PASSWORD_ENTRY (entry2), TRUE);
      g_object_set (entry2,
                    "placeholder-text", "Confirm",
                    "activates-default", TRUE,
                    NULL);
      sit_accessible_update_property (SIT_ACCESSIBLE (entry2),
                                      SIT_ACCESSIBLE_PROPERTY_LABEL, "Confirm",
                                      -1);
      g_signal_connect (entry2, "notify::text", G_CALLBACK (update_button), NULL);
      sit_box_append (SIT_BOX (box), entry2);

      button = sit_button_new_with_mnemonic ("_Done");
      sit_widget_add_css_class (button, "suggested-action");
      g_signal_connect (button, "clicked", G_CALLBACK (button_pressed), window);
      sit_widget_set_sensitive (button, FALSE);
      sit_header_bar_pack_end (SIT_HEADER_BAR (header), button);

      sit_window_set_default_widget (SIT_WINDOW (window), button);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
