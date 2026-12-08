/* Entry/Tagged Entry
 *
 * This example shows how to build a complex composite
 * entry using SitText, outside of GTK.
 *
 * This tagged entry can display tags and other widgets
 * inside the entry area.
 */

#include <glib/gi18n.h>
#include <sit/sit.h>
#include "demotaggedentry.h"

static SitWidget *spinner = NULL;

static void
closed_cb (DemoTaggedEntryTag *tag, DemoTaggedEntry *entry)
{
  demo_tagged_entry_remove_tag (entry, SIT_WIDGET (tag));
}

static void
add_tag (SitButton *button, DemoTaggedEntry *entry)
{
  DemoTaggedEntryTag *tag;

  tag = demo_tagged_entry_tag_new ("Blue");
  sit_widget_add_css_class (SIT_WIDGET (tag), "blue");
  demo_tagged_entry_tag_set_has_close_button (tag, TRUE);
  g_signal_connect (tag, "button-clicked", G_CALLBACK (closed_cb), entry);

  if (spinner == NULL)
    demo_tagged_entry_add_tag (entry, SIT_WIDGET (tag));
  else
    demo_tagged_entry_insert_tag_after (entry, SIT_WIDGET (tag), sit_widget_get_prev_sibling (spinner));
}

static void
toggle_spinner (SitCheckButton *button, DemoTaggedEntry *entry)
{
  if (spinner)
    {
      demo_tagged_entry_remove_tag (entry, spinner);
      spinner = NULL; 
    }
  else
    {
      spinner = sit_spinner_new ();
      sit_spinner_start (SIT_SPINNER (spinner));
      demo_tagged_entry_add_tag (entry, spinner);
    }
}

SitWidget *
do_tagged_entry (SitWidget *do_widget)
{
  static SitWidget *window = NULL;
  SitWidget *box;
  SitWidget *box2;
  SitWidget *entry;
  SitWidget *button;

  if (!window)
    {
      window = sit_window_new ();
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (do_widget));
      sit_window_set_title (SIT_WINDOW (window), "Tagged Entry");
      sit_window_set_default_size (SIT_WINDOW (window), 260, -1);
      sit_window_set_resizable (SIT_WINDOW (window), FALSE);

      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      box = sit_box_new (SIT_ORIENTATION_VERTICAL, 6);
      sit_widget_set_margin_start (box, 18);
      sit_widget_set_margin_end (box, 18);
      sit_widget_set_margin_top (box, 18);
      sit_widget_set_margin_bottom (box, 18);
      sit_window_set_child (SIT_WINDOW (window), box);

      entry = demo_tagged_entry_new ();
      sit_box_append (SIT_BOX (box), entry);

      box2 = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 6);
      sit_widget_set_halign (box2, SIT_ALIGN_END);
      sit_box_append (SIT_BOX (box), box2);

      button = sit_button_new_with_mnemonic ("Add _Tag");
      g_signal_connect (button, "clicked", G_CALLBACK (add_tag), entry);
      sit_box_append (SIT_BOX (box2), button);

      button = sit_check_button_new_with_mnemonic ("_Spinner");
      g_signal_connect (button, "toggled", G_CALLBACK (toggle_spinner), entry);
      sit_box_append (SIT_BOX (box2), button);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
