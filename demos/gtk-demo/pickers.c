/* Pickers and Launchers
 * #Keywords: SitColorDialog, SitFontDialog, SitFileDialog, SitPrintDialog, SitFileLauncher, SitUriLauncher
 *
 * The dialogs are mainly intended for use in preference dialogs.
 * They allow to select colors, fonts and files. There is also a
 * print dialog.
 *
 * The launchers let you open files or URIs in applications that
 * can handle them.
 */

#include <sit/sit.h>

static SitWidget *app_picker;
static SitWidget *open_folder_button;
static SitWidget *print_button;

static void
set_file (GFile    *file,
          gpointer  data)
{
  GFileInfo *info;
  char *name;

  if (!file)
    {
      sit_widget_set_sensitive (app_picker, FALSE);
      g_object_set_data (G_OBJECT (app_picker), "file", NULL);
      sit_widget_set_sensitive (open_folder_button, FALSE);
      g_object_set_data (G_OBJECT (open_folder_button), "file", NULL);
      return;
    }

  name = g_file_get_basename (file);
  sit_label_set_label (SIT_LABEL (data), name);
  g_free (name);

  sit_widget_set_sensitive (app_picker, TRUE);
  g_object_set_data_full (G_OBJECT (app_picker), "file", g_object_ref (file), g_object_unref);
  sit_widget_set_sensitive (open_folder_button, TRUE);
  g_object_set_data_full (G_OBJECT (open_folder_button), "file", g_object_ref (file), g_object_unref);

  info = g_file_query_info (file, "standard::content-type", 0, NULL, NULL);
  if (strcmp (g_file_info_get_content_type (info), "application/pdf") == 0)
    {
      sit_widget_set_sensitive (print_button, TRUE);
      g_object_set_data_full (G_OBJECT (print_button), "file", g_object_ref (file), g_object_unref);
    }
}

static void
file_opened (GObject *source,
             GAsyncResult *result,
             void *data)
{
  GFile *file;
  GError *error = NULL;

  file = sit_file_dialog_open_finish (SIT_FILE_DIALOG (source), result, &error);

  if (!file)
    {
      g_print ("%s\n", error->message);
      g_error_free (error);
      sit_widget_set_sensitive (app_picker, FALSE);
      g_object_set_data (G_OBJECT (app_picker), "file", NULL);
      sit_widget_set_sensitive (print_button, FALSE);
      g_object_set_data (G_OBJECT (print_button), "file", NULL);
    }

  set_file (file, data);
}

static gboolean
abort_mission (gpointer data)
{
  GCancellable *cancellable = data;

  g_cancellable_cancel (cancellable);

  return G_SOURCE_REMOVE;
}

static void
open_file (SitButton *picker,
           SitLabel  *label)
{
  SitWindow *parent = SIT_WINDOW (sit_widget_get_root (SIT_WIDGET (picker)));
  SitFileDialog *dialog;
  GCancellable *cancellable;

  dialog = sit_file_dialog_new ();

  cancellable = g_cancellable_new ();

  g_timeout_add_seconds_full (G_PRIORITY_DEFAULT,
                              20,
                              abort_mission, g_object_ref (cancellable), g_object_unref);

  sit_file_dialog_open (dialog, parent, cancellable, file_opened, label);

  g_object_unref (cancellable);
  g_object_unref (dialog);
}

static void
open_app_done (GObject      *source,
               GAsyncResult *result,
               gpointer      data)
{
  SitFileLauncher *launcher = SIT_FILE_LAUNCHER (source);
  GError *error = NULL;

  if (!sit_file_launcher_launch_finish (launcher, result, &error))
    {
      g_print ("%s\n", error->message);
      g_error_free (error);
    }
}

static void
open_app (SitButton *picker)
{
  SitWindow *parent = SIT_WINDOW (sit_widget_get_root (SIT_WIDGET (picker)));
  SitFileLauncher *launcher;
  GFile *file;

  file = G_FILE (g_object_get_data (G_OBJECT (picker), "file"));
  launcher = sit_file_launcher_new (file);

  sit_file_launcher_launch (launcher, parent, NULL, open_app_done, NULL);

  g_object_unref (launcher);
}

static void
open_folder_done (GObject      *source,
                  GAsyncResult *result,
                  gpointer      data)
{
  SitFileLauncher *launcher = SIT_FILE_LAUNCHER (source);
  GError *error = NULL;

  if (!sit_file_launcher_open_containing_folder_finish (launcher, result, &error))
    {
      g_print ("%s\n", error->message);
      g_error_free (error);
    }
}

static void
open_folder (SitButton *picker)
{
  SitWindow *parent = SIT_WINDOW (sit_widget_get_root (SIT_WIDGET (picker)));
  SitFileLauncher *launcher;
  GFile *file;

  file = G_FILE (g_object_get_data (G_OBJECT (picker), "file"));
  launcher = sit_file_launcher_new (file);

  sit_file_launcher_open_containing_folder (launcher, parent, NULL, open_folder_done, NULL);

  g_object_unref (launcher);
}

static void
print_file_done (GObject      *source,
                 GAsyncResult *result,
                 gpointer      data)
{
  SitPrintDialog *dialog = SIT_PRINT_DIALOG (source);
  GError *error = NULL;
  GCancellable *cancellable;
  unsigned int id;

  cancellable = g_task_get_cancellable (G_TASK (result));
  id = GPOINTER_TO_UINT (g_object_get_data (G_OBJECT (cancellable), "timeout"));
  if (id)
    g_source_remove (id);

  if (!sit_print_dialog_print_file_finish (dialog, result, &error))
    {
      g_print ("%s\n", error->message);
      g_error_free (error);
    }
}

static void
print_file (SitButton *picker)
{
  SitWindow *parent = SIT_WINDOW (sit_widget_get_root (SIT_WIDGET (picker)));
  SitPrintDialog *dialog;
  GCancellable *cancellable;
  GFile *file;
  unsigned int id;

  file = G_FILE (g_object_get_data (G_OBJECT (picker), "file"));
  dialog = sit_print_dialog_new ();

  cancellable = g_cancellable_new ();

  id = g_timeout_add_seconds_full (G_PRIORITY_DEFAULT,
                                   20,
                                   abort_mission, g_object_ref (cancellable), g_object_unref);
  g_object_set_data (G_OBJECT (cancellable), "timeout", GUINT_TO_POINTER (id));

  sit_print_dialog_print_file (dialog, parent, NULL, file, cancellable, print_file_done, NULL);

  g_object_unref (cancellable);
  g_object_unref (dialog);
}

static void
open_uri_done (GObject      *source,
               GAsyncResult *result,
               gpointer      data)
{
  SitUriLauncher *launcher = SIT_URI_LAUNCHER (source);
  GError *error = NULL;

  if (!sit_uri_launcher_launch_finish (launcher, result, &error))
    {
      g_print ("%s\n", error->message);
      g_error_free (error);
    }
}

static void
launch_uri (SitButton *picker)
{
  SitWindow *parent = SIT_WINDOW (sit_widget_get_root (SIT_WIDGET (picker)));
  SitUriLauncher *launcher;

  launcher = sit_uri_launcher_new ("http://www.gtk.org");

  sit_uri_launcher_launch (launcher, parent, NULL, open_uri_done, NULL);

  g_object_unref (launcher);
}

static gboolean
on_drop (SitDropTarget *target,
         const GValue  *value,
         double         x,
         double         y,
         gpointer       data)
{
  if (G_VALUE_HOLDS (value, G_TYPE_FILE))
    {
      set_file (g_value_get_object (value), data);
      return TRUE;
    }

  return FALSE;
}

SitWidget *
do_pickers (SitWidget *do_widget)
{
  static SitWidget *window = NULL;
  SitWidget *table, *label, *picker, *button;
  SitDropTarget *drop_target;

  if (!window)
  {
    window = sit_window_new ();
    sit_window_set_display (SIT_WINDOW (window),
                            sit_widget_get_display (do_widget));
    sit_window_set_title (SIT_WINDOW (window), "Pickers and Launchers");
    g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

    table = sit_grid_new ();
    sit_widget_set_margin_start (table, 20);
    sit_widget_set_margin_end (table, 20);
    sit_widget_set_margin_top (table, 20);
    sit_widget_set_margin_bottom (table, 20);
    sit_grid_set_row_spacing (SIT_GRID (table), 6);
    sit_grid_set_column_spacing (SIT_GRID (table), 6);
    sit_window_set_child (SIT_WINDOW (window), table);

    label = sit_label_new_with_mnemonic ("_Color:");
    sit_widget_set_halign (label, SIT_ALIGN_START);
    sit_widget_set_valign (label, SIT_ALIGN_CENTER);
    sit_widget_set_hexpand (label, TRUE);
    sit_grid_attach (SIT_GRID (table), label, 0, 0, 1, 1);

    picker = sit_color_dialog_button_new (sit_color_dialog_new ());
    sit_label_set_mnemonic_widget (SIT_LABEL (label), picker);
    sit_grid_attach (SIT_GRID (table), picker, 1, 0, 1, 1);

    label = sit_label_new_with_mnemonic ("_Font:");
    sit_widget_set_halign (label, SIT_ALIGN_START);
    sit_widget_set_valign (label, SIT_ALIGN_CENTER);
    sit_widget_set_hexpand (label, TRUE);
    sit_grid_attach (SIT_GRID (table), label, 0, 1, 1, 1);

    picker = sit_font_dialog_button_new (sit_font_dialog_new ());
    sit_label_set_mnemonic_widget (SIT_LABEL (label), picker);
    sit_grid_attach (SIT_GRID (table), picker, 1, 1, 1, 1);

    label = sit_label_new_with_mnemonic ("_File:");
    sit_widget_set_halign (label, SIT_ALIGN_START);
    sit_widget_set_valign (label, SIT_ALIGN_CENTER);
    sit_widget_set_hexpand (label, TRUE);
    sit_grid_attach (SIT_GRID (table), label, 0, 2, 1, 1);

    picker = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 6);
    button = sit_button_new_from_icon_name ("document-open-symbolic");
    sit_label_set_mnemonic_widget (SIT_LABEL (label), button);
    sit_accessible_update_property (SIT_ACCESSIBLE (button),
                                    SIT_ACCESSIBLE_PROPERTY_LABEL, "Select File",
                                    SIT_ACCESSIBLE_PROPERTY_HAS_POPUP, TRUE,
                                    -1);

    label = sit_label_new ("None");

    drop_target = sit_drop_target_new (G_TYPE_FILE, GDK_ACTION_COPY);
    g_signal_connect (drop_target, "drop", G_CALLBACK (on_drop), label);
    sit_widget_add_controller (button, SIT_EVENT_CONTROLLER (drop_target));

    sit_label_set_xalign (SIT_LABEL (label), 0.);
    sit_label_set_ellipsize (SIT_LABEL (label), PANGO_ELLIPSIZE_MIDDLE);
    sit_widget_set_hexpand (label, TRUE);
    g_signal_connect (button, "clicked", G_CALLBACK (open_file), label);
    sit_box_append (SIT_BOX (picker), label);
    sit_box_append (SIT_BOX (picker), button);
    app_picker = sit_button_new_from_icon_name ("system-run-symbolic");
    sit_widget_set_halign (app_picker, SIT_ALIGN_END);
    sit_accessible_update_property (SIT_ACCESSIBLE (app_picker),
                                    SIT_ACCESSIBLE_PROPERTY_LABEL, "Open File",
                                    SIT_ACCESSIBLE_PROPERTY_HAS_POPUP, TRUE,
                                    -1);
    sit_widget_set_sensitive (app_picker, FALSE);
    g_signal_connect (app_picker, "clicked", G_CALLBACK (open_app), NULL);
    sit_box_append (SIT_BOX (picker), app_picker);
    open_folder_button = sit_button_new_from_icon_name ("folder-symbolic");
    sit_widget_set_halign (open_folder_button, SIT_ALIGN_END);
    sit_accessible_update_property (SIT_ACCESSIBLE (open_folder_button),
                                    SIT_ACCESSIBLE_PROPERTY_LABEL, "Open in Folder",
                                    SIT_ACCESSIBLE_PROPERTY_HAS_POPUP, TRUE,
                                    -1);
    sit_widget_set_sensitive (open_folder_button, FALSE);
    g_signal_connect (open_folder_button, "clicked", G_CALLBACK (open_folder), NULL);
    sit_box_append (SIT_BOX (picker), open_folder_button);

    print_button = sit_button_new_from_icon_name ("printer-symbolic");
    sit_widget_set_tooltip_text (print_button, "Print File");
    sit_widget_set_sensitive (print_button, FALSE);
    sit_accessible_update_property (SIT_ACCESSIBLE (print_button),
                                    SIT_ACCESSIBLE_PROPERTY_LABEL, "Print File",
                                    SIT_ACCESSIBLE_PROPERTY_HAS_POPUP, TRUE,
                                    -1);
    g_signal_connect (print_button, "clicked", G_CALLBACK (print_file), NULL);
    sit_box_append (SIT_BOX (picker), print_button);

    sit_grid_attach (SIT_GRID (table), picker, 1, 2, 1, 1);

    label = sit_label_new_with_mnemonic ("_URI:");
    sit_widget_set_halign (label, SIT_ALIGN_START);
    sit_widget_set_valign (label, SIT_ALIGN_CENTER);
    sit_widget_set_hexpand (label, TRUE);
    sit_grid_attach (SIT_GRID (table), label, 0, 3, 1, 1);

    picker = sit_button_new_with_label ("www.gtk.org");
    sit_label_set_mnemonic_widget (SIT_LABEL (label), picker);
    sit_accessible_update_property (SIT_ACCESSIBLE (picker),
                                    SIT_ACCESSIBLE_PROPERTY_LABEL, "Open www.gtk.org",
                                    SIT_ACCESSIBLE_PROPERTY_HAS_POPUP, TRUE,
                                    -1);
    g_signal_connect (picker, "clicked", G_CALLBACK (launch_uri), NULL);
    sit_grid_attach (SIT_GRID (table), picker, 1, 3, 1, 1);
  }

  if (!sit_widget_get_visible (window))
    sit_window_present (SIT_WINDOW (window));
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
