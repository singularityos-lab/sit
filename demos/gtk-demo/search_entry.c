/* Entry/Search Entry
 *
 * SitSearchEntry provides an entry that is ready for search.
 *
 * Search entries have their "search-changed" signal delayed and
 * should be used when the search operation is slow, such as big
 * datasets to search, or online searches.
 *
 * SitSearchBar allows have a hidden search entry that 'springs
 * into action' upon keyboard input.
 */

#include <sit/sit.h>

static void
search_changed_cb (SitSearchEntry *entry,
                   SitLabel       *result_label)
{
  const char *text;
  text = sit_editable_get_text (SIT_EDITABLE (entry));
  sit_label_set_text (result_label, text ? text : "");
}

SitWidget *
do_search_entry (SitWidget *do_widget)
{
  static SitWidget *window = NULL;
  SitWidget *vbox;
  SitWidget *hbox;
  SitWidget *box;
  SitWidget *label;
  SitWidget *entry;
  SitWidget *searchbar;
  SitWidget *button;
  SitWidget *header;

  if (!window)
    {
      window = sit_window_new ();
      sit_window_set_title (SIT_WINDOW (window), "Type to Search");
      sit_window_set_transient_for (SIT_WINDOW (window), SIT_WINDOW (do_widget));
      sit_window_set_resizable (SIT_WINDOW (window), FALSE);
      sit_widget_set_size_request (window, 200, -1);
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      header = sit_header_bar_new ();
      sit_window_set_titlebar (SIT_WINDOW (window), header);

      vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
      sit_window_set_child (SIT_WINDOW (window), vbox);

      entry = sit_search_entry_new ();
      sit_widget_set_halign (entry, SIT_ALIGN_CENTER);
      searchbar = sit_search_bar_new ();
      sit_search_bar_connect_entry (SIT_SEARCH_BAR (searchbar), SIT_EDITABLE (entry));
      sit_search_bar_set_show_close_button (SIT_SEARCH_BAR (searchbar), FALSE);
      sit_search_bar_set_child (SIT_SEARCH_BAR (searchbar), entry);
      sit_box_append (SIT_BOX (vbox), searchbar);

      /* Hook the search bar to key presses */
      sit_search_bar_set_key_capture_widget (SIT_SEARCH_BAR (searchbar), window);

      box = sit_box_new (SIT_ORIENTATION_VERTICAL, 18);
      sit_widget_set_margin_start (box, 18);
      sit_widget_set_margin_end (box, 18);
      sit_widget_set_margin_top (box, 18);
      sit_widget_set_margin_bottom (box, 18);
      sit_box_append (SIT_BOX (vbox), box);

      /* Toggle button */
      button = sit_toggle_button_new ();
      sit_button_set_icon_name (SIT_BUTTON (button), "system-search-symbolic");
      g_object_bind_property (button, "active",
                              searchbar, "search-mode-enabled",
                              G_BINDING_BIDIRECTIONAL);
      sit_header_bar_pack_end (SIT_HEADER_BAR (header), button);

      /* Result */
      hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 10);
      sit_box_append (SIT_BOX (box), hbox);

      label = sit_label_new ("Searching for:");
      sit_label_set_xalign (SIT_LABEL (label), 0.0);
      sit_box_append (SIT_BOX (hbox), label);

      label = sit_label_new ("");
      sit_box_append (SIT_BOX (hbox), label);

      g_signal_connect (entry, "search-changed",
                        G_CALLBACK (search_changed_cb), label);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
