/* Entry/Undo and Redo
 *
 * SitEntry can provide basic Undo/Redo support using standard keyboard
 * accelerators such as Control+z to undo and Control+Shift+z to redo.
 * Additionally, Control+y can be used to redo.
 *
 * Use sit_entry_set_enable_undo() to enable undo/redo support.
 */

#include <glib/gi18n.h>
#include <sit/sit.h>

SitWidget *
do_entry_undo (SitWidget *do_widget)
{
  static SitWidget *window = NULL;
  SitWidget *vbox;
  SitWidget *label;
  SitWidget *entry;

  if (!window)
    {
      window = sit_window_new ();
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (do_widget));
      sit_window_set_title (SIT_WINDOW (window), "Undo and Redo");
      sit_window_set_resizable (SIT_WINDOW (window), FALSE);
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 12);
      sit_widget_set_margin_start (vbox, 18);
      sit_widget_set_margin_end (vbox, 18);
      sit_widget_set_margin_top (vbox, 18);
      sit_widget_set_margin_bottom (vbox, 18);
      sit_window_set_child (SIT_WINDOW (window), vbox);

      label = sit_label_new (NULL);
      sit_label_set_markup (SIT_LABEL (label),
                            "Use Control+z or Control+Shift+z to undo or redo changes");
      sit_box_append (SIT_BOX (vbox), label);

      /* Create our entry */
      entry = sit_entry_new ();
      sit_editable_set_enable_undo (SIT_EDITABLE (entry), TRUE);
      sit_box_append (SIT_BOX (vbox), entry);

      sit_accessible_update_relation (SIT_ACCESSIBLE (entry),
                                      SIT_ACCESSIBLE_RELATION_LABELLED_BY, label, NULL,
                                      -1);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
