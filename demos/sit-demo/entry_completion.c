/* Entry/Completion
 *
 * SitEntryCompletion provides a mechanism for adding support for
 * completion in SitEntry.
 *
 */

#include <glib/gi18n.h>
#include <sit/sit.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

/* Creates a tree model containing the completions */
static SitTreeModel *
create_completion_model (void)
{
  const char *strings[] = {
    "GNOME",
    "gnominious",
    "Gnomonic projection",
    "Gnosophy",
    "total",
    "totally",
    "toto",
    "tottery",
    "totterer",
    "Totten trust",
    "Tottenham hotspurs",
    "totipotent",
    "totipotency",
    "totemism",
    "totem pole",
    "Totara",
    "totalizer",
    "totalizator",
    "totalitarianism",
    "total parenteral nutrition",
    "total eclipse",
    "Totipresence",
    "Totipalmi",
    "zombie",
    "aæx",
    "aæy",
    "aæz",
    NULL
  };
  int i;
  SitListStore *store;
  SitTreeIter iter;

  store = sit_list_store_new (1, G_TYPE_STRING);

  for (i = 0; strings[i]; i++)
    {
      /* Append one word */
      sit_list_store_append (store, &iter);
      sit_list_store_set (store, &iter, 0, strings[i], -1);
    }

  return SIT_TREE_MODEL (store);
}


SitWidget *
do_entry_completion (SitWidget *do_widget)
{
  static SitWidget *window = NULL;
  SitWidget *vbox;
  SitWidget *label;
  SitWidget *entry;
  SitEntryCompletion *completion;
  SitTreeModel *completion_model;

  if (!window)
    {
      window = sit_window_new ();
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (do_widget));
      sit_window_set_title (SIT_WINDOW (window), "Completion");
      sit_window_set_resizable (SIT_WINDOW (window), FALSE);
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 12);
      sit_widget_set_margin_start (vbox, 18);
      sit_widget_set_margin_end (vbox, 18);
      sit_widget_set_margin_top (vbox, 18);
      sit_widget_set_margin_bottom (vbox, 18);
      sit_window_set_child (SIT_WINDOW (window), vbox);

      label = sit_label_new (NULL);
      sit_label_set_markup (SIT_LABEL (label), "Try writing <b>total</b> or <b>gnome</b> for example.");
      sit_box_append (SIT_BOX (vbox), label);

      /* Create our entry */
      entry = sit_entry_new ();
      sit_box_append (SIT_BOX (vbox), entry);

      sit_accessible_update_relation (SIT_ACCESSIBLE (entry),
                                      SIT_ACCESSIBLE_RELATION_LABELLED_BY, label, NULL,
                                      -1);
      sit_accessible_update_property (SIT_ACCESSIBLE (entry),
                                      SIT_ACCESSIBLE_PROPERTY_AUTOCOMPLETE, SIT_ACCESSIBLE_AUTOCOMPLETE_LIST,
                                      -1);

      /* Create the completion object */
      completion = sit_entry_completion_new ();

      /* Assign the completion to the entry */
      sit_entry_set_completion (SIT_ENTRY (entry), completion);
      g_object_unref (completion);

      /* Create a tree model and use it as the completion model */
      completion_model = create_completion_model ();
      sit_entry_completion_set_model (completion, completion_model);
      g_object_unref (completion_model);

      /* Use model column 0 as the text column */
      sit_entry_completion_set_text_column (completion, 0);

      sit_entry_completion_set_inline_completion (completion, TRUE);
      sit_entry_completion_set_inline_selection (completion, TRUE);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
