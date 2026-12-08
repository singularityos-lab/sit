/* Dialogs
 * #Keywords: SitMessageDialog
 *
 * Dialogs are used to pop up transient windows for information
 * and user feedback.
 */

#include <glib/gi18n.h>
#include <sit/sit.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

static SitWidget *window = NULL;
static SitWidget *entry1 = NULL;
static SitWidget *entry2 = NULL;

static void
message_dialog_clicked (SitButton *button,
                        gpointer   user_data)
{
  SitWidget *dialog;
  static int i = 1;

  dialog = sit_message_dialog_new (SIT_WINDOW (window),
                                   SIT_DIALOG_MODAL | SIT_DIALOG_DESTROY_WITH_PARENT,
                                   SIT_MESSAGE_INFO,
                                   SIT_BUTTONS_OK_CANCEL,
                                   "Test message");
  sit_message_dialog_format_secondary_text (SIT_MESSAGE_DIALOG (dialog),
                                            ngettext ("Has been shown once", "Has been shown %d times", i), i);
  g_signal_connect (dialog, "response", G_CALLBACK (sit_window_destroy), NULL);
  sit_window_present (SIT_WINDOW (dialog));
  i++;
}

typedef struct {
  SitWidget *local_entry1;
  SitWidget *local_entry2;
  SitWidget *global_entry1;
  SitWidget *global_entry2;
} ResponseData;

static void
on_dialog_response (SitDialog *dialog,
                    int        response,
                    gpointer   user_data)
{
  ResponseData *data = user_data;

  if (response == SIT_RESPONSE_OK)
    {
      sit_editable_set_text (SIT_EDITABLE (data->global_entry1),
                             sit_editable_get_text (SIT_EDITABLE (data->local_entry1)));
      sit_editable_set_text (SIT_EDITABLE (data->global_entry2),
                             sit_editable_get_text (SIT_EDITABLE (data->local_entry2)));
    }

  sit_window_destroy (SIT_WINDOW (dialog));
}

static void
interactive_dialog_clicked (SitButton *button,
                            gpointer   user_data)
{
  SitWidget *content_area;
  SitWidget *dialog;
  SitWidget *table;
  SitWidget *local_entry1;
  SitWidget *local_entry2;
  SitWidget *label;
  ResponseData *data;

  dialog = sit_dialog_new_with_buttons ("Interactive Dialog",
                                        SIT_WINDOW (window),
                                        SIT_DIALOG_MODAL| SIT_DIALOG_DESTROY_WITH_PARENT|SIT_DIALOG_USE_HEADER_BAR,
                                        _("_OK"), SIT_RESPONSE_OK,
                                        _("_Cancel"), SIT_RESPONSE_CANCEL,
                                        NULL);

  sit_dialog_set_default_response (SIT_DIALOG (dialog), SIT_RESPONSE_OK);

  content_area = sit_dialog_get_content_area (SIT_DIALOG (dialog));

  table = sit_grid_new ();
  sit_widget_set_hexpand (table, TRUE);
  sit_widget_set_vexpand (table, TRUE);
  sit_widget_set_halign (table, SIT_ALIGN_CENTER);
  sit_widget_set_valign (table, SIT_ALIGN_CENTER);
  sit_box_append (SIT_BOX (content_area), table);
  sit_grid_set_row_spacing (SIT_GRID (table), 6);
  sit_grid_set_column_spacing (SIT_GRID (table), 6);

  label = sit_label_new_with_mnemonic ("_Entry 1");
  sit_grid_attach (SIT_GRID (table), label, 0, 0, 1, 1);
  local_entry1 = sit_entry_new ();
  sit_editable_set_text (SIT_EDITABLE (local_entry1), sit_editable_get_text (SIT_EDITABLE (entry1)));
  sit_grid_attach (SIT_GRID (table), local_entry1, 1, 0, 1, 1);
  sit_label_set_mnemonic_widget (SIT_LABEL (label), local_entry1);

  label = sit_label_new_with_mnemonic ("E_ntry 2");
  sit_grid_attach (SIT_GRID (table), label, 0, 1, 1, 1);

  local_entry2 = sit_entry_new ();
  sit_editable_set_text (SIT_EDITABLE (local_entry2), sit_editable_get_text (SIT_EDITABLE (entry2)));
  sit_grid_attach (SIT_GRID (table), local_entry2, 1, 1, 1, 1);
  sit_label_set_mnemonic_widget (SIT_LABEL (label), local_entry2);

  data = g_new (ResponseData, 1);
  data->local_entry1 = local_entry1;
  data->local_entry2 = local_entry2;
  data->global_entry1 = entry1;
  data->global_entry2 = entry2;

  g_signal_connect_data (dialog, "response",
                         G_CALLBACK (on_dialog_response),
                         data, (GClosureNotify) g_free,
                         0);

  sit_window_present (SIT_WINDOW (dialog));
}

SitWidget *
do_dialog (SitWidget *do_widget)
{
  SitWidget *vbox;
  SitWidget *vbox2;
  SitWidget *hbox;
  SitWidget *button;
  SitWidget *table;
  SitWidget *label;

  if (!window)
    {
      window = sit_window_new ();
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (do_widget));
      sit_window_set_title (SIT_WINDOW (window), "Dialogs");
      sit_window_set_resizable (SIT_WINDOW (window), FALSE);
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 8);
      sit_widget_set_margin_start (vbox, 8);
      sit_widget_set_margin_end (vbox, 8);
      sit_widget_set_margin_top (vbox, 8);
      sit_widget_set_margin_bottom (vbox, 8);
      sit_window_set_child (SIT_WINDOW (window), vbox);

      /* Standard message dialog */
      hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 8);
      sit_box_append (SIT_BOX (vbox), hbox);
      button = sit_button_new_with_mnemonic ("_Message Dialog");
      g_signal_connect (button, "clicked",
                        G_CALLBACK (message_dialog_clicked), NULL);
      sit_box_append (SIT_BOX (hbox), button);

      sit_box_append (SIT_BOX (vbox), sit_separator_new (SIT_ORIENTATION_HORIZONTAL));

      /* Interactive dialog*/
      hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 8);
      sit_box_append (SIT_BOX (vbox), hbox);
      vbox2 = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);

      button = sit_button_new_with_mnemonic ("_Interactive Dialog");
      g_signal_connect (button, "clicked",
                        G_CALLBACK (interactive_dialog_clicked), NULL);
      sit_box_append (SIT_BOX (hbox), vbox2);
      sit_box_append (SIT_BOX (vbox2), button);

      table = sit_grid_new ();
      sit_grid_set_row_spacing (SIT_GRID (table), 4);
      sit_grid_set_column_spacing (SIT_GRID (table), 4);
      sit_box_append (SIT_BOX (hbox), table);

      label = sit_label_new_with_mnemonic ("_Entry 1");
      sit_grid_attach (SIT_GRID (table), label, 0, 0, 1, 1);

      entry1 = sit_entry_new ();
      sit_grid_attach (SIT_GRID (table), entry1, 1, 0, 1, 1);
      sit_label_set_mnemonic_widget (SIT_LABEL (label), entry1);

      label = sit_label_new_with_mnemonic ("E_ntry 2");
      sit_grid_attach (SIT_GRID (table), label, 0, 1, 1, 1);

      entry2 = sit_entry_new ();
      sit_grid_attach (SIT_GRID (table), entry2, 1, 1, 1, 1);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
