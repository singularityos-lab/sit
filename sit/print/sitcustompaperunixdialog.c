/* SitCustomPaperUnixDialog
 * Copyright (C) 2006 Alexander Larsson <alexl@redhat.com>
 * Copyright © 2006, 2007, 2008 Christian Persch
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */


#include "config.h"
#include <string.h>
#include <locale.h>

#ifdef HAVE__NL_MEASUREMENT_MEASUREMENT
#include <langinfo.h>
#endif

#include <glib/gi18n-lib.h>

#include "deprecated/sitdialogprivate.h"

#include "sitcustompaperunixdialog.h"
#include "sitprintbackendprivate.h"
#include "sitprintutilsprivate.h"

#define LEGACY_CUSTOM_PAPER_FILENAME ".gtk-custom-papers"
#define CUSTOM_PAPER_FILENAME "custom-papers"


typedef struct
{
  SitUnit    display_unit;
  SitWidget *spin_button;
} UnitWidget;

struct _SitCustomPaperUnixDialog
{
  SitDialog parent_instance;

  SitWidget *listview;
  SitWidget *values_box;
  SitWidget *printer_combo;
  SitWidget *width_widget;
  SitWidget *height_widget;
  SitWidget *top_widget;
  SitWidget *bottom_widget;
  SitWidget *left_widget;
  SitWidget *right_widget;

  gulong printer_inserted_tag;

  guint request_details_tag;
  SitPrinter *request_details_printer;

  guint non_user_change : 1;

  GListStore *custom_paper_list;
  GListModel *printer_list;

  GList *print_backends;
};

typedef struct _SitCustomPaperUnixDialogClass SitCustomPaperUnixDialogClass;

struct _SitCustomPaperUnixDialogClass
{
  SitDialogClass parent_class;
};


enum {
  PRINTER_LIST_COL_NAME,
  PRINTER_LIST_COL_PRINTER,
  PRINTER_LIST_N_COLS
};


G_DEFINE_TYPE (SitCustomPaperUnixDialog, sit_custom_paper_unix_dialog, SIT_TYPE_DIALOG)


static void sit_custom_paper_unix_dialog_constructed (GObject *object);
static void sit_custom_paper_unix_dialog_finalize  (GObject                *object);
static void populate_dialog                        (SitCustomPaperUnixDialog *dialog);



SitUnit
_sit_print_get_default_user_units (void)
{
  /* Translate to the default units to use for presenting
   * lengths to the user. Translate to default:inch if you
   * want inches, otherwise translate to default:mm.
   * Do *not* translate it to "predefinito:mm", if it
   * it isn't default:mm or default:inch it will not work
   */
  char *e = _("default:mm");

#ifdef HAVE__NL_MEASUREMENT_MEASUREMENT
  char *imperial = NULL;

  imperial = nl_langinfo (_NL_MEASUREMENT_MEASUREMENT);
  if (imperial && imperial[0] == 2 )
    return SIT_UNIT_INCH;  /* imperial */
  if (imperial && imperial[0] == 1 )
    return SIT_UNIT_MM;  /* metric */
#endif

  if (strcmp (e, "default:inch")==0)
    return SIT_UNIT_INCH;
  else if (strcmp (e, "default:mm"))
    g_warning ("Whoever translated default:mm did so wrongly.");
  return SIT_UNIT_MM;
}

static char *
custom_paper_get_legacy_filename (void)
{
  char *filename;

  filename = g_build_filename (g_get_home_dir (),
                               LEGACY_CUSTOM_PAPER_FILENAME, NULL);
  g_assert (filename != NULL);
  return filename;
}

static char *
custom_paper_get_filename (void)
{
  char *filename;

  filename = g_build_filename (g_get_user_config_dir (),
                               "gtk-4.0",
                               CUSTOM_PAPER_FILENAME, NULL);
  g_assert (filename != NULL);
  return filename;
}

GList *
_sit_load_custom_papers (void)
{
  GKeyFile *keyfile;
  char *filename;
  char **groups;
  gsize n_groups, i;
  gboolean load_ok;
  GList *result = NULL;

  filename = custom_paper_get_filename ();

  keyfile = g_key_file_new ();
  load_ok = g_key_file_load_from_file (keyfile, filename, 0, NULL);
  g_free (filename);
  if (!load_ok)
    {
      /* try legacy file */
      filename = custom_paper_get_legacy_filename ();
      load_ok = g_key_file_load_from_file (keyfile, filename, 0, NULL);
      g_free (filename);
    }
  if (!load_ok)
    {
      g_key_file_free (keyfile);
      return NULL;
    }

  groups = g_key_file_get_groups (keyfile, &n_groups);
  for (i = 0; i < n_groups; ++i)
    {
      SitPageSetup *page_setup;

      page_setup = sit_page_setup_new_from_key_file (keyfile, groups[i], NULL);
      if (!page_setup)
        continue;

      result = g_list_prepend (result, page_setup);
    }

  g_strfreev (groups);
  g_key_file_free (keyfile);

  return g_list_reverse (result);
}

void
sit_print_load_custom_papers (GListStore *store)
{
  GList *papers, *p;
  SitPageSetup *page_setup;

  g_list_store_remove_all (store);

  papers = _sit_load_custom_papers ();
  for (p = papers; p; p = p->next)
    {
      page_setup = p->data;
      g_list_store_append (store, page_setup);
      g_object_unref (page_setup);
    }

  g_list_free (papers);
}

static void
sit_print_save_custom_papers (GListStore *store)
{
  GKeyFile *keyfile;
  char *filename, *data, *parentdir;
  gsize len;
  int i = 0;

  keyfile = g_key_file_new ();

  for (i = 0; i < g_list_model_get_n_items (G_LIST_MODEL (store)); i++)
    {
      SitPageSetup *page_setup;
      char group[32];

      page_setup = g_list_model_get_item (G_LIST_MODEL (store), i);
      g_snprintf (group, sizeof (group), "Paper%u", i);
      sit_page_setup_to_key_file (page_setup, keyfile, group);
      g_object_unref (page_setup);
    }

  filename = custom_paper_get_filename ();
  parentdir = g_build_filename (g_get_user_config_dir (),
                                "gtk-4.0",
                                NULL);
  if (g_mkdir_with_parents (parentdir, 0700) == 0)
    {
      data = g_key_file_to_data (keyfile, &len, NULL);
      g_file_set_contents (filename, data, len, NULL);
      g_free (data);
    }
  g_free (parentdir);
  g_free (filename);
}

static void
sit_custom_paper_unix_dialog_class_init (SitCustomPaperUnixDialogClass *class)
{
  G_OBJECT_CLASS (class)->constructed = sit_custom_paper_unix_dialog_constructed;
  G_OBJECT_CLASS (class)->finalize = sit_custom_paper_unix_dialog_finalize;
}

static void
custom_paper_dialog_response_cb (SitDialog *dialog,
                                 int        response,
                                 gpointer   user_data)
{
  SitCustomPaperUnixDialog *self = SIT_CUSTOM_PAPER_UNIX_DIALOG (dialog);

  sit_print_save_custom_papers (self->custom_paper_list);
}

static gboolean
match_func (gpointer item, gpointer user_data)
{
  return !sit_printer_is_virtual (SIT_PRINTER (item));
}

static void
sit_custom_paper_unix_dialog_init (SitCustomPaperUnixDialog *dialog)
{
  SitPrinter *printer;
  GListStore *printer_list;
  GListStore *printer_list_list;
  GListModel *full_list;
  SitFilter *filter;

G_GNUC_BEGIN_IGNORE_DEPRECATIONS
  sit_dialog_set_use_header_bar_from_setting (SIT_DIALOG (dialog));
G_GNUC_END_IGNORE_DEPRECATIONS

  dialog->print_backends = NULL;

  dialog->request_details_printer = NULL;
  dialog->request_details_tag = 0;

  printer_list_list = g_list_store_new (G_TYPE_LIST_MODEL);
  printer_list = g_list_store_new (SIT_TYPE_PRINTER);
  printer = sit_printer_new (_("Margins from Printer…"), NULL, FALSE);
  g_list_store_append (printer_list, printer);
  g_object_unref (printer);
  g_list_store_append (printer_list_list, printer_list);
  g_object_unref (printer_list);

  full_list = G_LIST_MODEL (sit_flatten_list_model_new (G_LIST_MODEL (printer_list_list)));

  filter = SIT_FILTER (sit_custom_filter_new (match_func, NULL, NULL));
  dialog->printer_list = G_LIST_MODEL (sit_filter_list_model_new (full_list, filter));

  dialog->custom_paper_list = g_list_store_new (SIT_TYPE_PAGE_SETUP);
  sit_print_load_custom_papers (dialog->custom_paper_list);

  populate_dialog (dialog);

  g_signal_connect (dialog, "response", G_CALLBACK (custom_paper_dialog_response_cb), NULL);
}

static void
sit_custom_paper_unix_dialog_constructed (GObject *object)
{
  gboolean use_header;

  G_OBJECT_CLASS (sit_custom_paper_unix_dialog_parent_class)->constructed (object);

G_GNUC_BEGIN_IGNORE_DEPRECATIONS
  g_object_get (object, "use-header-bar", &use_header, NULL);
  if (!use_header)
    {
      sit_dialog_add_buttons (SIT_DIALOG (object),
                              _("_Close"), SIT_RESPONSE_CLOSE,
                              NULL);
      sit_dialog_set_default_response (SIT_DIALOG (object), SIT_RESPONSE_CLOSE);
    }
G_GNUC_END_IGNORE_DEPRECATIONS
}

static void
sit_custom_paper_unix_dialog_finalize (GObject *object)
{
  SitCustomPaperUnixDialog *dialog = SIT_CUSTOM_PAPER_UNIX_DIALOG (object);
  GList *node;

  if (dialog->printer_list)
    {
      g_signal_handler_disconnect (dialog->printer_list, dialog->printer_inserted_tag);
      g_object_unref (dialog->printer_list);
      dialog->printer_list = NULL;
    }

  if (dialog->request_details_tag)
    {
      g_signal_handler_disconnect (dialog->request_details_printer,
                                   dialog->request_details_tag);
      g_object_unref (dialog->request_details_printer);
      dialog->request_details_printer = NULL;
      dialog->request_details_tag = 0;
    }

  g_clear_object (&dialog->custom_paper_list);

  for (node = dialog->print_backends; node; node = node->next)
    sit_print_backend_destroy (SIT_PRINT_BACKEND (node->data));
  g_list_free_full (dialog->print_backends, g_object_unref);
  dialog->print_backends = NULL;

  G_OBJECT_CLASS (sit_custom_paper_unix_dialog_parent_class)->finalize (object);
}

/**
 * sit_custom_paper_unix_dialog_new:
 * @title: (nullable): the title of the dialog
 * @parent: (nullable): transient parent of the dialog
 *
 * Creates a new custom paper dialog.
 *
 * Returns: the new `SitCustomPaperUnixDialog`
 */
SitWidget *
_sit_custom_paper_unix_dialog_new (SitWindow   *parent,
                                   const char *title)
{
  SitWidget *result;

  if (title == NULL)
    title = _("Manage Custom Sizes");

  result = g_object_new (SIT_TYPE_CUSTOM_PAPER_UNIX_DIALOG,
                         "title", title,
                         "transient-for", parent,
                         "modal", parent != NULL,
                         "destroy-with-parent", TRUE,
                         "resizable", FALSE,
                         NULL);

  return result;
}

static void
load_print_backends (SitCustomPaperUnixDialog *dialog)
{
  GListModel *full_list;
  GListStore *printer_list_list;
  GList *node;

  full_list = sit_filter_list_model_get_model (SIT_FILTER_LIST_MODEL (dialog->printer_list));
  printer_list_list = G_LIST_STORE (sit_flatten_list_model_get_model (SIT_FLATTEN_LIST_MODEL (full_list)));

  if (g_module_supported ())
    dialog->print_backends = sit_print_backend_load_modules ();

  for (node = dialog->print_backends; node != NULL; node = node->next)
    {
      SitPrintBackend *backend = SIT_PRINT_BACKEND (node->data);
      g_list_store_append (printer_list_list, sit_print_backend_get_printers (backend));
    }
}

static void unit_widget_changed (SitCustomPaperUnixDialog *dialog);

static SitWidget *
new_unit_widget (SitCustomPaperUnixDialog *dialog,
                 SitUnit                   unit,
                 SitWidget                *mnemonic_label)
{
  SitWidget *hbox, *button, *label;
  UnitWidget *data;

  data = g_new0 (UnitWidget, 1);
  data->display_unit = unit;

  hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 6);

  button = sit_spin_button_new_with_range (0.0, 9999.0, 1);
  sit_widget_set_valign (button, SIT_ALIGN_BASELINE_FILL);
  if (unit == SIT_UNIT_INCH)
    sit_spin_button_set_digits (SIT_SPIN_BUTTON (button), 2);
  else
    sit_spin_button_set_digits (SIT_SPIN_BUTTON (button), 1);

  sit_box_append (SIT_BOX (hbox), button);

  data->spin_button = button;

  g_signal_connect_swapped (button, "value-changed",
                            G_CALLBACK (unit_widget_changed), dialog);

  if (unit == SIT_UNIT_INCH)
    label = sit_label_new (_("inch"));
  else
    label = sit_label_new (_("mm"));
  sit_widget_set_valign (label, SIT_ALIGN_BASELINE_FILL);

  sit_box_append (SIT_BOX (hbox), label);
  sit_label_set_mnemonic_widget (SIT_LABEL (mnemonic_label), button);

  g_object_set_data_full (G_OBJECT (hbox), "unit-data", data, g_free);

  return hbox;
}

static double
unit_widget_get (SitWidget *unit_widget)
{
  UnitWidget *data = g_object_get_data (G_OBJECT (unit_widget), "unit-data");
  return _sit_print_convert_to_mm (sit_spin_button_get_value (SIT_SPIN_BUTTON (data->spin_button)),
                                   data->display_unit);
}

static void
unit_widget_set (SitWidget *unit_widget,
                 double     value)
{
  UnitWidget *data;

  data = g_object_get_data (G_OBJECT (unit_widget), "unit-data");
  sit_spin_button_set_value (SIT_SPIN_BUTTON (data->spin_button),
                             _sit_print_convert_from_mm (value, data->display_unit));
}

static void
update_combo_sensitivity_from_printers (SitCustomPaperUnixDialog *dialog)
{
  gboolean sensitive = FALSE;

  if (g_list_model_get_n_items (dialog->printer_list) > 1)
    sensitive = TRUE;

  sit_widget_set_sensitive (dialog->printer_combo, sensitive);
}

static void
update_custom_widgets_from_list (SitCustomPaperUnixDialog *dialog)
{
  GListModel *model;
  SitPageSetup *page_setup;

  model = G_LIST_MODEL (sit_list_view_get_model (SIT_LIST_VIEW (dialog->listview)));
  page_setup = sit_single_selection_get_selected_item (SIT_SINGLE_SELECTION (model));

  dialog->non_user_change = TRUE;
  if (page_setup != NULL)
    {
      unit_widget_set (dialog->width_widget,
                       sit_page_setup_get_paper_width (page_setup, SIT_UNIT_MM));
      unit_widget_set (dialog->height_widget,
                       sit_page_setup_get_paper_height (page_setup, SIT_UNIT_MM));
      unit_widget_set (dialog->top_widget,
                       sit_page_setup_get_top_margin (page_setup, SIT_UNIT_MM));
      unit_widget_set (dialog->bottom_widget,
                       sit_page_setup_get_bottom_margin (page_setup, SIT_UNIT_MM));
      unit_widget_set (dialog->left_widget,
                       sit_page_setup_get_left_margin (page_setup, SIT_UNIT_MM));
      unit_widget_set (dialog->right_widget,
                       sit_page_setup_get_right_margin (page_setup, SIT_UNIT_MM));

      sit_widget_set_sensitive (dialog->values_box, TRUE);
    }
  else
    {
      sit_widget_set_sensitive (dialog->values_box, FALSE);
    }

  if (dialog->printer_list)
    update_combo_sensitivity_from_printers (dialog);
  dialog->non_user_change = FALSE;
}

static void
selected_custom_paper_changed (GObject                  *list,
                               GParamSpec               *pspec,
                               SitCustomPaperUnixDialog *dialog)
{
  update_custom_widgets_from_list (dialog);
}

static void
unit_widget_changed (SitCustomPaperUnixDialog *dialog)
{
  double w, h, top, bottom, left, right;
  GListModel *model;
  SitPageSetup *page_setup;
  SitPaperSize *paper_size;

  if (dialog->non_user_change)
    return;

  model = G_LIST_MODEL (sit_list_view_get_model (SIT_LIST_VIEW (dialog->listview)));
  page_setup = sit_single_selection_get_selected_item (SIT_SINGLE_SELECTION (model));

  if (page_setup != NULL)
    {
      w = unit_widget_get (dialog->width_widget);
      h = unit_widget_get (dialog->height_widget);

      paper_size = sit_page_setup_get_paper_size (page_setup);
      sit_paper_size_set_size (paper_size, w, h, SIT_UNIT_MM);

      top = unit_widget_get (dialog->top_widget);
      bottom = unit_widget_get (dialog->bottom_widget);
      left = unit_widget_get (dialog->left_widget);
      right = unit_widget_get (dialog->right_widget);

      sit_page_setup_set_top_margin (page_setup, top, SIT_UNIT_MM);
      sit_page_setup_set_bottom_margin (page_setup, bottom, SIT_UNIT_MM);
      sit_page_setup_set_left_margin (page_setup, left, SIT_UNIT_MM);
      sit_page_setup_set_right_margin (page_setup, right, SIT_UNIT_MM);
    }
}

static gboolean
custom_paper_name_used (SitCustomPaperUnixDialog *dialog,
                        const char               *name)
{
  SitPageSetup *page_setup;
  SitPaperSize *paper_size;
  guint i;

  for (i = 0; i < g_list_model_get_n_items (G_LIST_MODEL (dialog->custom_paper_list)); i++)
    {
      page_setup = g_list_model_get_item (G_LIST_MODEL (dialog->custom_paper_list), i);
      paper_size = sit_page_setup_get_paper_size (page_setup);
      if (strcmp (name, sit_paper_size_get_name (paper_size)) == 0)
        {
          g_object_unref (page_setup);
          return TRUE;
        }
      g_object_unref (page_setup);
    }

  return FALSE;
}

static void
add_custom_paper (SitCustomPaperUnixDialog *dialog)
{
  SitPageSetup *page_setup;
  SitPaperSize *paper_size;
  char *name;
  int i;

  i = 1;
  name = NULL;
  do
    {
      g_free (name);
      name = g_strdup_printf (_("Custom Size %d"), i);
      i++;
    } while (custom_paper_name_used (dialog, name));

  page_setup = sit_page_setup_new ();
  paper_size = sit_paper_size_new_custom (name, name,
                                          sit_page_setup_get_paper_width (page_setup, SIT_UNIT_MM),
                                          sit_page_setup_get_paper_height (page_setup, SIT_UNIT_MM),
                                          SIT_UNIT_MM);
  sit_page_setup_set_paper_size (page_setup, paper_size);
  sit_paper_size_free (paper_size);

  g_list_store_append (dialog->custom_paper_list, page_setup);
  g_object_unref (page_setup);

  /* FIXME start editing */

  g_free (name);
}

static void
remove_custom_paper (SitCustomPaperUnixDialog *dialog)
{
  GListModel *model;
  guint selected;

  model = G_LIST_MODEL (sit_list_view_get_model (SIT_LIST_VIEW (dialog->listview)));
  selected = sit_single_selection_get_selected (SIT_SINGLE_SELECTION (model));
  if (selected != SIT_INVALID_LIST_POSITION)
    g_list_store_remove (dialog->custom_paper_list, selected);
}

static void
set_margins_from_printer (SitCustomPaperUnixDialog *dialog,
                          SitPrinter               *printer)
{
  double top, bottom, left, right;

  top = bottom = left = right = 0;
  if (!sit_printer_get_hard_margins (printer, &top, &bottom, &left, &right))
    return;

  dialog->non_user_change = TRUE;
  unit_widget_set (dialog->top_widget, _sit_print_convert_to_mm (top, SIT_UNIT_POINTS));
  unit_widget_set (dialog->bottom_widget, _sit_print_convert_to_mm (bottom, SIT_UNIT_POINTS));
  unit_widget_set (dialog->left_widget, _sit_print_convert_to_mm (left, SIT_UNIT_POINTS));
  unit_widget_set (dialog->right_widget, _sit_print_convert_to_mm (right, SIT_UNIT_POINTS));
  dialog->non_user_change = FALSE;

  /* Only send one change */
  unit_widget_changed (dialog);
}

static void
get_margins_finished_callback (SitPrinter               *printer,
                               gboolean                  success,
                               SitCustomPaperUnixDialog *dialog)
{
  g_signal_handler_disconnect (dialog->request_details_printer,
                               dialog->request_details_tag);
  g_object_unref (dialog->request_details_printer);
  dialog->request_details_tag = 0;
  dialog->request_details_printer = NULL;

  if (success)
    set_margins_from_printer (dialog, printer);

  sit_drop_down_set_selected (SIT_DROP_DOWN (dialog->printer_combo), 0);
}

static void
margins_from_printer_changed (SitCustomPaperUnixDialog *dialog)
{
  guint selected;
  SitPrinter *printer;

  if (dialog->request_details_tag)
    {
      g_signal_handler_disconnect (dialog->request_details_printer,
                                   dialog->request_details_tag);
      g_object_unref (dialog->request_details_printer);
      dialog->request_details_printer = NULL;
      dialog->request_details_tag = 0;
    }

  selected = sit_drop_down_get_selected (SIT_DROP_DOWN (dialog->printer_combo));
  if (selected != 0)
    {
      GListModel *model;

      model = sit_drop_down_get_model (SIT_DROP_DOWN (dialog->printer_combo));
      printer = g_list_model_get_item (model, selected);

      if (printer)
        {
          if (sit_printer_has_details (printer))
            {
              set_margins_from_printer (dialog, printer);
              sit_drop_down_set_selected (SIT_DROP_DOWN (dialog->printer_combo), 0);
            }
          else
            {
              dialog->request_details_printer = g_object_ref (printer);
              dialog->request_details_tag =
                g_signal_connect (printer, "details-acquired",
                                  G_CALLBACK (get_margins_finished_callback), dialog);
              sit_printer_request_details (printer);
            }

          g_object_unref (printer);
        }
    }
}

static SitWidget *
wrap_in_frame (const char *label,
               SitWidget   *child)
{
  SitWidget *frame, *label_widget;
  char *bold_text;

  label_widget = sit_label_new (NULL);
  sit_widget_set_halign (label_widget, SIT_ALIGN_START);
  sit_widget_set_valign (label_widget, SIT_ALIGN_CENTER);

  bold_text = g_markup_printf_escaped ("<b>%s</b>", label);
  sit_label_set_markup (SIT_LABEL (label_widget), bold_text);
  g_free (bold_text);

  frame = sit_box_new (SIT_ORIENTATION_VERTICAL, 6);
  sit_box_append (SIT_BOX (frame), label_widget);

  sit_widget_set_margin_start (child, 12);
  sit_widget_set_halign (child, SIT_ALIGN_FILL);
  sit_widget_set_valign (child, SIT_ALIGN_FILL);

  sit_box_append (SIT_BOX (frame), child);

  return frame;
}

static void
setup_item (SitSignalListItemFactory *factory,
            SitListItem              *item)
{
  sit_list_item_set_child (item, sit_editable_label_new (""));
}

static void
label_changed (GObject     *object,
               GParamSpec  *pspec,
               SitListItem *item)
{
  SitPageSetup *page_setup;
  SitPaperSize *paper_size;
  const char *new_text;

  page_setup = sit_list_item_get_item (item);

  new_text = sit_editable_get_text (SIT_EDITABLE (object));

  paper_size = sit_paper_size_new_custom (new_text, new_text,
                                          sit_page_setup_get_paper_width (page_setup, SIT_UNIT_MM),
                                          sit_page_setup_get_paper_height (page_setup, SIT_UNIT_MM), SIT_UNIT_MM);
  sit_page_setup_set_paper_size (page_setup, paper_size);
  sit_paper_size_free (paper_size);
}

static void
state_changed (SitWidget     *item,
               SitStateFlags  old_state,
               SitWidget     *label)
{
  gboolean selected;

  selected = (sit_widget_get_state_flags (item) & SIT_STATE_FLAG_SELECTED) != 0;
  sit_editable_set_editable (SIT_EDITABLE (label), selected);
}

static void
bind_item (SitSignalListItemFactory *factory,
           SitListItem              *item)
{
  SitPageSetup *page_setup;
  SitPaperSize *paper_size;
  SitWidget *label;

  page_setup = sit_list_item_get_item (item);
  label = sit_list_item_get_child (item);

  paper_size = sit_page_setup_get_paper_size (page_setup);
  sit_editable_set_text (SIT_EDITABLE (label),
                         sit_paper_size_get_display_name (paper_size));
  g_signal_connect (label, "notify::text",
                    G_CALLBACK (label_changed), item);
  g_signal_connect (sit_widget_get_parent (label), "state-flags-changed",
                    G_CALLBACK (state_changed), label);
}

static void
unbind_item (SitSignalListItemFactory *factory,
             SitListItem              *item)
{
  SitWidget *label;

  label = sit_list_item_get_child (item);
  g_signal_handlers_disconnect_by_func (label, label_changed, item);
  g_signal_handlers_disconnect_by_func (sit_widget_get_parent (label), state_changed, label);
}

static void
setup_printer_item (SitSignalListItemFactory *factory,
                    SitListItem              *item)
{
  SitWidget *label;

  label = sit_label_new ("");
  sit_widget_set_halign (label, SIT_ALIGN_START);
  sit_list_item_set_child (item, label);
}

static void
bind_printer_item (SitSignalListItemFactory *factory,
                   SitListItem              *item)
{
  SitPrinter *printer;
  SitWidget *label;

  printer = sit_list_item_get_item (item);
  label = sit_list_item_get_child (item);

  sit_label_set_label (SIT_LABEL (label), sit_printer_get_name (printer));
}

static void
populate_dialog (SitCustomPaperUnixDialog *dialog)
{
  SitDialog *cpu_dialog = SIT_DIALOG (dialog);
  SitWidget *content_area;
  SitWidget *grid, *label, *widget, *frame, *combo;
  SitWidget *hbox, *vbox, *listview, *scrolled, *toolbar, *button;
  SitUnit user_units;
  SitSelectionModel *model;
  SitListItemFactory *factory;

G_GNUC_BEGIN_IGNORE_DEPRECATIONS
  content_area = sit_dialog_get_content_area (cpu_dialog);
G_GNUC_END_IGNORE_DEPRECATIONS

  sit_box_set_spacing (SIT_BOX (content_area), 2); /* 2 * 5 + 2 = 12 */

  hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 18);
  sit_widget_set_margin_start (hbox, 20);
  sit_widget_set_margin_end (hbox, 20);
  sit_widget_set_margin_top (hbox, 20);
  sit_widget_set_margin_bottom (hbox, 20);
  sit_box_append (SIT_BOX (content_area), hbox);

  vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
  sit_box_append (SIT_BOX (hbox), vbox);

  scrolled = sit_scrolled_window_new ();
  sit_widget_set_vexpand (scrolled, TRUE);
  sit_scrolled_window_set_policy (SIT_SCROLLED_WINDOW (scrolled),
                                  SIT_POLICY_NEVER, SIT_POLICY_AUTOMATIC);
  sit_scrolled_window_set_has_frame (SIT_SCROLLED_WINDOW (scrolled), TRUE);
  sit_box_append (SIT_BOX (vbox), scrolled);

  model = SIT_SELECTION_MODEL (sit_single_selection_new (g_object_ref (G_LIST_MODEL (dialog->custom_paper_list))));
  g_signal_connect (model, "notify::selected", G_CALLBACK (selected_custom_paper_changed), dialog);

  factory = sit_signal_list_item_factory_new ();
  g_signal_connect (factory, "setup", G_CALLBACK (setup_item), NULL);
  g_signal_connect (factory, "bind", G_CALLBACK (bind_item), NULL);
  g_signal_connect (factory, "unbind", G_CALLBACK (unbind_item), NULL);

  listview = sit_list_view_new (model, factory);
  sit_widget_set_size_request (listview, 140, -1);

  dialog->listview = listview;

  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (scrolled), listview);

  toolbar = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);

  sit_widget_add_css_class (toolbar, "linked");

  sit_box_append (SIT_BOX (vbox), toolbar);

  button = sit_button_new_from_icon_name ("list-add-symbolic");
  g_signal_connect_swapped (button, "clicked", G_CALLBACK (add_custom_paper), dialog);

  sit_box_append (SIT_BOX (toolbar), button);

  button = sit_button_new_from_icon_name ("list-remove-symbolic");
  g_signal_connect_swapped (button, "clicked", G_CALLBACK (remove_custom_paper), dialog);

  sit_box_append (SIT_BOX (toolbar), button);

  user_units = _sit_print_get_default_user_units ();

  vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 18);
  dialog->values_box = vbox;
  sit_box_append (SIT_BOX (hbox), vbox);

  grid = sit_grid_new ();

  sit_grid_set_row_spacing (SIT_GRID (grid), 6);
  sit_grid_set_column_spacing (SIT_GRID (grid), 12);

  label = sit_label_new_with_mnemonic (_("_Width:"));
  sit_widget_set_halign (label, SIT_ALIGN_START);
  sit_widget_set_valign (label, SIT_ALIGN_BASELINE_FILL);
  sit_grid_attach (SIT_GRID (grid), label, 0, 0, 1, 1);

  widget = new_unit_widget (dialog, user_units, label);
  dialog->width_widget = widget;
  sit_grid_attach (SIT_GRID (grid), widget, 1, 0, 1, 1);

  label = sit_label_new_with_mnemonic (_("_Height:"));
  sit_widget_set_halign (label, SIT_ALIGN_START);
  sit_widget_set_valign (label, SIT_ALIGN_BASELINE_FILL);
  sit_grid_attach (SIT_GRID (grid), label, 0, 1, 1, 1);

  widget = new_unit_widget (dialog, user_units, label);
  dialog->height_widget = widget;
  sit_grid_attach (SIT_GRID (grid), widget, 1, 1, 1, 1);

  frame = wrap_in_frame (_("Paper Size"), grid);
  sit_box_append (SIT_BOX (vbox), frame);

  grid = sit_grid_new ();
  sit_grid_set_row_spacing (SIT_GRID (grid), 6);
  sit_grid_set_column_spacing (SIT_GRID (grid), 12);

  label = sit_label_new_with_mnemonic (_("_Top:"));
  sit_widget_set_halign (label, SIT_ALIGN_START);
  sit_widget_set_valign (label, SIT_ALIGN_BASELINE_FILL);
  sit_grid_attach (SIT_GRID (grid), label, 0, 0, 1, 1);

  widget = new_unit_widget (dialog, user_units, label);
  dialog->top_widget = widget;
  sit_grid_attach (SIT_GRID (grid), widget, 1, 0, 1, 1);

  label = sit_label_new_with_mnemonic (_("_Bottom:"));
  sit_widget_set_halign (label, SIT_ALIGN_START);
  sit_widget_set_valign (label, SIT_ALIGN_BASELINE_FILL);
  sit_grid_attach (SIT_GRID (grid), label, 0, 1, 1, 1);

  widget = new_unit_widget (dialog, user_units, label);
  dialog->bottom_widget = widget;
  sit_grid_attach (SIT_GRID (grid), widget, 1, 1, 1, 1);

  label = sit_label_new_with_mnemonic (_("_Left:"));
  sit_widget_set_halign (label, SIT_ALIGN_START);
  sit_widget_set_valign (label, SIT_ALIGN_BASELINE_FILL);
  sit_grid_attach (SIT_GRID (grid), label, 0, 2, 1, 1);

  widget = new_unit_widget (dialog, user_units, label);
  dialog->left_widget = widget;
  sit_grid_attach (SIT_GRID (grid), widget, 1, 2, 1, 1);

  label = sit_label_new_with_mnemonic (_("_Right:"));
  sit_widget_set_halign (label, SIT_ALIGN_START);
  sit_widget_set_valign (label, SIT_ALIGN_BASELINE_FILL);
  sit_grid_attach (SIT_GRID (grid), label, 0, 3, 1, 1);

  widget = new_unit_widget (dialog, user_units, label);
  dialog->right_widget = widget;
  sit_grid_attach (SIT_GRID (grid), widget, 1, 3, 1, 1);

  hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
  sit_grid_attach (SIT_GRID (grid), hbox, 0, 4, 2, 1);

  combo = sit_drop_down_new (g_object_ref (dialog->printer_list), NULL);

  factory = sit_signal_list_item_factory_new ();
  g_signal_connect (factory, "setup", G_CALLBACK (setup_printer_item), dialog);
  g_signal_connect (factory, "bind", G_CALLBACK (bind_printer_item), dialog);
  sit_drop_down_set_factory (SIT_DROP_DOWN (combo), factory);
  g_object_unref (factory);

  dialog->printer_combo = combo;

  dialog->printer_inserted_tag =
    g_signal_connect_swapped (dialog->printer_list, "items-changed",
                              G_CALLBACK (update_combo_sensitivity_from_printers), dialog);
  update_combo_sensitivity_from_printers (dialog);

  sit_drop_down_set_selected (SIT_DROP_DOWN (combo), 0);
  sit_box_append (SIT_BOX (hbox), combo);

  g_signal_connect_swapped (combo, "notify::selected",
                            G_CALLBACK (margins_from_printer_changed), dialog);

  frame = wrap_in_frame (_("Paper Margins"), grid);
  sit_box_append (SIT_BOX (vbox), frame);

  update_custom_widgets_from_list (dialog);

  if (g_list_model_get_n_items (G_LIST_MODEL (dialog->custom_paper_list)) == 0)
    add_custom_paper (dialog);

  load_print_backends (dialog);
}
