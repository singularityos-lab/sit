/* Overlay/Interactive Overlay
 * #Keywords: SitOverlay
 *
 * Shows widgets in static positions over a main widget.
 *
 * The overlaid widgets can be interactive controls such
 * as the entry in this example, or just decorative, like
 * the big blue label.
 */

#include <sit/sit.h>

static void
do_number (SitButton *button, SitEntry *entry)
{
  sit_editable_set_text (SIT_EDITABLE (entry), sit_button_get_label (button));
}

SitWidget *
do_overlay (SitWidget *do_widget)
{
  static SitWidget *window = NULL;

  if (!window)
    {
      SitWidget *overlay;
      SitWidget *grid;
      SitWidget *button;
      SitWidget *vbox;
      SitWidget *label;
      SitWidget *entry;
      int i, j;
      char *text;

      window = sit_window_new ();
      sit_window_set_default_size (SIT_WINDOW (window), 500, 510);
      sit_window_set_title (SIT_WINDOW (window), "Interactive Overlay");

      overlay = sit_overlay_new ();
      grid = sit_grid_new ();
      sit_overlay_set_child (SIT_OVERLAY (overlay), grid);

      entry = sit_entry_new ();

      for (j = 0; j < 5; j++)
        {
          for (i = 0; i < 5; i++)
            {
              text = g_strdup_printf ("%d", 5*j + i);
              button = sit_button_new_with_label (text);
              g_free (text);
              sit_widget_set_hexpand (button, TRUE);
              sit_widget_set_vexpand (button, TRUE);
              g_signal_connect (button, "clicked", G_CALLBACK (do_number), entry);
              sit_grid_attach (SIT_GRID (grid), button, i, j, 1, 1);
            }
        }

      vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 10);
      sit_widget_set_can_target (vbox, FALSE);
      sit_overlay_add_overlay (SIT_OVERLAY (overlay), vbox);
      sit_widget_set_halign (vbox, SIT_ALIGN_CENTER);
      sit_widget_set_valign (vbox, SIT_ALIGN_START);

      label = sit_label_new ("<span foreground='blue' weight='ultrabold' font='40'>Numbers</span>");
      sit_label_set_use_markup (SIT_LABEL (label), TRUE);
      sit_widget_set_can_target (label, FALSE);
      sit_widget_set_margin_top (label, 8);
      sit_widget_set_margin_bottom (label, 8);
      sit_box_append (SIT_BOX (vbox), label);

      vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 10);
      sit_overlay_add_overlay (SIT_OVERLAY (overlay), vbox);
      sit_widget_set_halign (vbox, SIT_ALIGN_CENTER);
      sit_widget_set_valign (vbox, SIT_ALIGN_CENTER);

      sit_entry_set_placeholder_text (SIT_ENTRY (entry), "Your Lucky Number");
      sit_widget_set_margin_top (entry, 8);
      sit_widget_set_margin_bottom (entry, 8);
      sit_box_append (SIT_BOX (vbox), entry);

      sit_window_set_child (SIT_WINDOW (window), overlay);
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
