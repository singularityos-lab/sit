/* SitPrintUnixDialog
 * Copyright (C) 2006 John (J5) Palmieri  <johnp@redhat.com>
 * Copyright (C) 2006 Alexander Larsson <alexl@redhat.com>
 * Copyright © 2006, 2007 Christian Persch
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#include "config.h"

#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdio.h>
#include <math.h>

#include <glib/gi18n-lib.h>

#include "sitmarshalers.h"
#include "deprecated/sitdialogprivate.h"

#include "sitprintunixdialog.h"

#include "sitcustompaperunixdialog.h"
#include "sitprintbackendprivate.h"
#include "sitprinterprivate.h"
#include "sitprinteroptionwidgetprivate.h"
#include "sitprintutilsprivate.h"
#include "sitpagethumbnailprivate.h"


G_GNUC_BEGIN_IGNORE_DEPRECATIONS

/**
 * SitPrintUnixDialog:
 *
 * A print dialog for platforms which don’t provide a native
 * print dialog, like Unix.
 *
 * <picture>
 *   <source srcset="printdialog-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="An example SitPrintUnixDialog" src="printdialog.png">
 * </picture>
 *
 * It can be used very much like any other GTK dialog, at the cost of
 * the portability offered by the high-level printing API with
 * [class@Sit.PrintOperation].
 *
 * In order to print something with `SitPrintUnixDialog`, you need to
 * use [method@Sit.PrintUnixDialog.get_selected_printer] to obtain a
 * [class@Sit.Printer] object and use it to construct a [class@Sit.PrintJob]
 * using [ctor@Sit.PrintJob.new].
 *
 * `SitPrintUnixDialog` uses the following response values:
 *
 * - %SIT_RESPONSE_OK: for the “Print” button
 * - %SIT_RESPONSE_APPLY: for the “Preview” button
 * - %SIT_RESPONSE_CANCEL: for the “Cancel” button
 *
 * # SitPrintUnixDialog as SitBuildable
 *
 * The `SitPrintUnixDialog` implementation of the `SitBuildable` interface
 * exposes its @notebook internal children with the name “notebook”.
 *
 * An example of a `SitPrintUnixDialog` UI definition fragment:
 *
 * ```xml
 * <object class="SitPrintUnixDialog" id="dialog1">
 *   <child internal-child="notebook">
 *     <object class="SitNotebook" id="notebook">
 *       <child>
 *         <object type="SitNotebookPage">
 *           <property name="tab_expand">False</property>
 *           <property name="tab_fill">False</property>
 *           <property name="tab">
 *             <object class="SitLabel" id="tablabel">
 *               <property name="label">Tab label</property>
 *             </object>
 *           </property>
 *           <property name="child">
 *             <object class="SitLabel" id="tabcontent">
 *               <property name="label">Content on notebook tab</property>
 *             </object>
 *           </property>
 *         </object>
 *       </child>
 *     </object>
 *   </child>
 * </object>
 * ```
 *
 * # CSS nodes
 *
 * `SitPrintUnixDialog` has a single CSS node with name window. The style classes
 * dialog and print are added.
 */


#define EXAMPLE_PAGE_AREA_SIZE 110
#define RULER_DISTANCE 7.5
#define RULER_RADIUS 2


static void     sit_print_unix_dialog_constructed  (GObject            *object);
static void     sit_print_unix_dialog_dispose      (GObject            *object);
static void     sit_print_unix_dialog_finalize     (GObject            *object);
static void     sit_print_unix_dialog_set_property (GObject            *object,
                                                    guint               prop_id,
                                                    const GValue       *value,
                                                    GParamSpec         *pspec);
static void     sit_print_unix_dialog_get_property (GObject            *object,
                                                    guint               prop_id,
                                                    GValue             *value,
                                                    GParamSpec         *pspec);
static void     unschedule_idle_mark_conflicts     (SitPrintUnixDialog *dialog);
static void     selected_printer_changed           (SitPrintUnixDialog *dialog);
static void     clear_per_printer_ui               (SitPrintUnixDialog *dialog);
static void     printer_added_cb                   (GListModel         *model,
                                                    guint               position,
                                                    guint               removed,
                                                    guint               added,
                                                    SitPrintUnixDialog *dialog);
static void     printer_status_cb                  (SitPrintBackend    *backend,
                                                    SitPrinter         *printer,
                                                    SitPrintUnixDialog *dialog);
static void     update_collate_icon                (SitToggleButton    *toggle_button,
                                                    SitPrintUnixDialog *dialog);
static void     error_dialogs                      (SitPrintUnixDialog *print_dialog,
						    int                 print_dialog_response_id,
						    gpointer            data);
static gboolean page_range_entry_focus_changed     (SitWidget          *entry,
                                                    GParamSpec         *pspec,
                                                    SitPrintUnixDialog *dialog);
static void     update_page_range_entry_sensitivity(SitWidget          *button,
						    SitPrintUnixDialog *dialog);
static void     update_print_at_entry_sensitivity  (SitWidget          *button,
						    SitPrintUnixDialog *dialog);
static void     update_print_at_option             (SitPrintUnixDialog *dialog);
static void     update_dialog_from_capabilities    (SitPrintUnixDialog *dialog);
static gboolean is_printer_active                  (gpointer            item,
                                                    gpointer            data);
static  int     default_printer_list_sort_func     (gconstpointer        a,
                                                    gconstpointer        b,
						    gpointer             user_data);
static void     update_number_up_layout            (SitPrintUnixDialog  *dialog);
static void     draw_page                          (SitDrawingArea      *da,
						    cairo_t             *cr,
                                                    int                  width,
                                                    int                  height,
                                                    gpointer             data);


static gboolean dialog_get_collate                 (SitPrintUnixDialog *dialog);
static gboolean dialog_get_reverse                 (SitPrintUnixDialog *dialog);
static int      dialog_get_n_copies                (SitPrintUnixDialog *dialog);

static gboolean set_active_printer                 (SitPrintUnixDialog *dialog,
                                                    const char         *printer_name);
static void redraw_page_layout_preview             (SitPrintUnixDialog *dialog);
static GListModel *load_print_backends             (SitPrintUnixDialog *dialog);

/* SitBuildable */
static void sit_print_unix_dialog_buildable_init                    (SitBuildableIface *iface);
static GObject *sit_print_unix_dialog_buildable_get_internal_child  (SitBuildable *buildable,
                                                                     SitBuilder   *builder,
                                                                     const char   *childname);

static const char common_paper_sizes[][16] = {
  "na_letter",
  "na_legal",
  "iso_a4",
  "iso_a5",
  "roc_16k",
  "iso_b5",
  "jis_b5",
  "na_number-10",
  "iso_dl",
  "jpn_chou3",
  "na_ledger",
  "iso_a3",
};

/* Keep in line with liststore defined in sitprintunixdialog.ui */
enum {
  PAGE_SETUP_LIST_COL_PAGE_SETUP,
  PAGE_SETUP_LIST_COL_IS_SEPARATOR,
  PAGE_SETUP_LIST_N_COLS
};

/* Keep in line with liststore defined in sitprintunixdialog.ui */
enum {
  PRINTER_LIST_COL_ICON,
  PRINTER_LIST_COL_NAME,
  PRINTER_LIST_COL_STATE,
  PRINTER_LIST_COL_JOBS,
  PRINTER_LIST_COL_LOCATION,
  PRINTER_LIST_COL_PRINTER_OBJ,
  PRINTER_LIST_N_COLS
};

enum {
  PROP_0,
  PROP_PAGE_SETUP,
  PROP_CURRENT_PAGE,
  PROP_PRINT_SETTINGS,
  PROP_SELECTED_PRINTER,
  PROP_MANUAL_CAPABILITIES,
  PROP_SUPPORT_SELECTION,
  PROP_HAS_SELECTION,
  PROP_EMBED_PAGE_SETUP
};

typedef struct _SitPrintUnixDialogClass    SitPrintUnixDialogClass;

struct _SitPrintUnixDialog
{
  SitDialog parent_instance;

  SitWidget *notebook;

  SitWidget *printer_list;

  SitPrintCapabilities manual_capabilities;
  SitPrintCapabilities printer_capabilities;

  SitPageSetup *page_setup;
  gboolean page_setup_set;
  gboolean embed_page_setup;
  GListStore *page_setup_list;
  GListStore *custom_paper_list;
  GListStore *manage_papers_list;

  gboolean support_selection;
  gboolean has_selection;

  SitWidget *all_pages_radio;
  SitWidget *current_page_radio;
  SitWidget *selection_radio;
  SitWidget *range_table;
  SitWidget *page_range_radio;
  SitWidget *page_range_entry;

  SitWidget *copies_spin;
  SitWidget *collate_check;
  SitWidget *reverse_check;
  SitWidget *page_collate_preview;
  SitWidget *page_a1;
  SitWidget *page_a2;
  SitWidget *page_b1;
  SitWidget *page_b2;
  SitWidget *page_layout_preview;
  SitWidget *scale_spin;
  SitWidget *page_set_combo;
  SitWidget *print_now_radio;
  SitWidget *print_at_radio;
  SitWidget *print_at_entry;
  SitWidget *print_hold_radio;
  SitWidget *paper_size_combo;
  SitWidget *orientation_combo;
  gboolean internal_page_setup_change;
  gboolean updating_print_at;
  SitPrinterOptionWidget *pages_per_sheet;
  SitPrinterOptionWidget *duplex;
  SitPrinterOptionWidget *paper_type;
  SitPrinterOptionWidget *paper_source;
  SitPrinterOptionWidget *output_tray;
  SitPrinterOptionWidget *job_prio;
  SitPrinterOptionWidget *billing_info;
  SitPrinterOptionWidget *cover_before;
  SitPrinterOptionWidget *cover_after;
  SitPrinterOptionWidget *number_up_layout;

  SitWidget *conflicts_widget;

  SitWidget *job_page;
  SitWidget *finishing_table;
  SitWidget *finishing_page;
  SitWidget *image_quality_table;
  SitWidget *image_quality_page;
  SitWidget *color_table;
  SitWidget *color_page;

  SitWidget *advanced_vbox;
  SitWidget *advanced_page;

  SitWidget *extension_point;

  /* These are set initially on selected printer (either default printer,
   * printer taken from set settings, or user-selected), but when any
   * setting is changed by the user it is cleared.
   */
  SitPrintSettings *initial_settings;

  SitPrinterOption *number_up_layout_n_option;
  SitPrinterOption *number_up_layout_2_option;

  /* This is the initial printer set by set_settings. We look for it in
   * the added printers. We clear this whenever the user manually changes
   * to another printer, when the user changes a setting or when we find
   * this printer.
   */
  char *waiting_for_printer;
  gboolean internal_printer_change;

  GList *print_backends;

  SitPrinter *current_printer;
  SitPrinter *request_details_printer;
  gulong request_details_tag;
  SitPrinterOptionSet *options;
  gulong options_changed_handler;
  gulong mark_conflicts_id;

  char *format_for_printer;

  int current_page;
};

struct _SitPrintUnixDialogClass
{
  SitDialogClass parent_class;
};

G_DEFINE_TYPE_WITH_CODE (SitPrintUnixDialog, sit_print_unix_dialog, SIT_TYPE_DIALOG,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_BUILDABLE,
                                                sit_print_unix_dialog_buildable_init))

static SitBuildableIface *parent_buildable_iface;

static gboolean
is_default_printer (SitPrintUnixDialog *dialog,
                    SitPrinter         *printer)
{
  if (dialog->format_for_printer)
    return strcmp (dialog->format_for_printer,
                   sit_printer_get_name (printer)) == 0;
 else
   return sit_printer_is_default (printer);
}

static const char *css_data = ""
  "page-thumbnail {\n"
  "  border: 1px solid #e6e5e4;\n"
  "  background: white;\n"
  "}\n"
  "page-thumbnail > label {\n"
  "  font-family: Sans;\n"
  "  font-size: 9pt;\n"
  "  color: #2e3436;\n"
  "}\n";

static void
ensure_fallback_style (void)
{
  GdkDisplay *display;
  SitCssProvider *provider;

  if (!sit_is_initialized ())
    return;

  display = gdk_display_get_default ();
  if (!display)
    return;

  provider = sit_css_provider_new ();

  sit_css_provider_load_from_string (provider, css_data);

  sit_style_context_add_provider_for_display (display,
                                              SIT_STYLE_PROVIDER (provider),
                                              SIT_STYLE_PROVIDER_PRIORITY_FALLBACK);

  g_object_unref (provider);
}

static void
sit_print_unix_dialog_class_init (SitPrintUnixDialogClass *class)
{
  GObjectClass *object_class;
  SitWidgetClass *widget_class;

  ensure_fallback_style ();

  g_type_ensure (SIT_TYPE_PAGE_THUMBNAIL);

  object_class = (GObjectClass *) class;
  widget_class = (SitWidgetClass *) class;

  object_class->constructed = sit_print_unix_dialog_constructed;
  object_class->finalize = sit_print_unix_dialog_finalize;
  object_class->dispose = sit_print_unix_dialog_dispose;
  object_class->set_property = sit_print_unix_dialog_set_property;
  object_class->get_property = sit_print_unix_dialog_get_property;

  /**
   * SitPrintUnixDialog:page-setup:
   *
   * The `SitPageSetup` object to use.
   */
  g_object_class_install_property (object_class,
                                   PROP_PAGE_SETUP,
                                   g_param_spec_object ("page-setup", NULL, NULL,
                                                        SIT_TYPE_PAGE_SETUP,
                                                        G_PARAM_READWRITE));

  /**
   * SitPrintUnixDialog:current-page:
   *
   * The current page in the document.
   */
  g_object_class_install_property (object_class,
                                   PROP_CURRENT_PAGE,
                                   g_param_spec_int ("current-page", NULL, NULL,
                                                     -1,
                                                     G_MAXINT,
                                                     -1,
                                                     G_PARAM_READWRITE));

  /**
   * SitPrintUnixDialog:print-settings: (getter get_settings) (setter set_settings)
   *
   * The `SitPrintSettings` object used for this dialog.
   */
  g_object_class_install_property (object_class,
                                   PROP_PRINT_SETTINGS,
                                   g_param_spec_object ("print-settings", NULL, NULL,
                                                        SIT_TYPE_PRINT_SETTINGS,
                                                        G_PARAM_READWRITE));

  /**
   * SitPrintUnixDialog:selected-printer:
   *
   * The `SitPrinter` which is selected.
   */
  g_object_class_install_property (object_class,
                                   PROP_SELECTED_PRINTER,
                                   g_param_spec_object ("selected-printer", NULL, NULL,
                                                        SIT_TYPE_PRINTER,
                                                        G_PARAM_READABLE));

  /**
   * SitPrintUnixDialog:manual-capabilities:
   *
   * Capabilities the application can handle.
   */
  g_object_class_install_property (object_class,
                                   PROP_MANUAL_CAPABILITIES,
                                   g_param_spec_flags ("manual-capabilities", NULL, NULL,
                                                       SIT_TYPE_PRINT_CAPABILITIES,
                                                       0,
                                                       G_PARAM_READWRITE));

  /**
   * SitPrintUnixDialog:support-selection:
   *
   * Whether the dialog supports selection.
   */
  g_object_class_install_property (object_class,
                                   PROP_SUPPORT_SELECTION,
                                   g_param_spec_boolean ("support-selection", NULL, NULL,
                                                         FALSE,
                                                         G_PARAM_READWRITE));

  /**
   * SitPrintUnixDialog:has-selection:
   *
   * Whether the application has a selection.
   */
  g_object_class_install_property (object_class,
                                   PROP_HAS_SELECTION,
                                   g_param_spec_boolean ("has-selection", NULL, NULL,
                                                         FALSE,
                                                         G_PARAM_READWRITE));

   /**
    * SitPrintUnixDialog:embed-page-setup:
    *
    * %TRUE if the page setup controls are embedded.
    */
   g_object_class_install_property (object_class,
                                   PROP_EMBED_PAGE_SETUP,
                                   g_param_spec_boolean ("embed-page-setup", NULL, NULL,
                                                         FALSE,
                                                         G_PARAM_READWRITE));

  /* Bind class to template
   */
  sit_widget_class_set_template_from_resource (widget_class,
					       "/org/gtk/libgtk/print/ui/sitprintunixdialog.ui");

  /* SitTreeView / SitTreeModel */
  sit_widget_class_bind_template_child (widget_class, SitPrintUnixDialog, printer_list);

  /* General Widgetry */
  sit_widget_class_bind_template_child (widget_class, SitPrintUnixDialog, notebook);
  sit_widget_class_bind_template_child (widget_class, SitPrintUnixDialog, all_pages_radio);
  sit_widget_class_bind_template_child (widget_class, SitPrintUnixDialog, all_pages_radio);
  sit_widget_class_bind_template_child (widget_class, SitPrintUnixDialog, current_page_radio);
  sit_widget_class_bind_template_child (widget_class, SitPrintUnixDialog, selection_radio);
  sit_widget_class_bind_template_child (widget_class, SitPrintUnixDialog, range_table);
  sit_widget_class_bind_template_child (widget_class, SitPrintUnixDialog, page_range_radio);
  sit_widget_class_bind_template_child (widget_class, SitPrintUnixDialog, page_range_entry);
  sit_widget_class_bind_template_child (widget_class, SitPrintUnixDialog, copies_spin);
  sit_widget_class_bind_template_child (widget_class, SitPrintUnixDialog, collate_check);
  sit_widget_class_bind_template_child (widget_class, SitPrintUnixDialog, reverse_check);
  sit_widget_class_bind_template_child (widget_class, SitPrintUnixDialog, page_collate_preview);
  sit_widget_class_bind_template_child (widget_class, SitPrintUnixDialog, page_a1);
  sit_widget_class_bind_template_child (widget_class, SitPrintUnixDialog, page_a2);
  sit_widget_class_bind_template_child (widget_class, SitPrintUnixDialog, page_b1);
  sit_widget_class_bind_template_child (widget_class, SitPrintUnixDialog, page_b2);
  sit_widget_class_bind_template_child (widget_class, SitPrintUnixDialog, page_layout_preview);
  sit_widget_class_bind_template_child (widget_class, SitPrintUnixDialog, scale_spin);
  sit_widget_class_bind_template_child (widget_class, SitPrintUnixDialog, page_set_combo);
  sit_widget_class_bind_template_child (widget_class, SitPrintUnixDialog, print_now_radio);
  sit_widget_class_bind_template_child (widget_class, SitPrintUnixDialog, print_at_radio);
  sit_widget_class_bind_template_child (widget_class, SitPrintUnixDialog, print_at_entry);
  sit_widget_class_bind_template_child (widget_class, SitPrintUnixDialog, print_hold_radio);
  sit_widget_class_bind_template_child (widget_class, SitPrintUnixDialog, paper_size_combo);
  sit_widget_class_bind_template_child (widget_class, SitPrintUnixDialog, orientation_combo);
  sit_widget_class_bind_template_child (widget_class, SitPrintUnixDialog, conflicts_widget);
  sit_widget_class_bind_template_child (widget_class, SitPrintUnixDialog, job_page);
  sit_widget_class_bind_template_child (widget_class, SitPrintUnixDialog, finishing_table);
  sit_widget_class_bind_template_child (widget_class, SitPrintUnixDialog, finishing_page);
  sit_widget_class_bind_template_child (widget_class, SitPrintUnixDialog, image_quality_table);
  sit_widget_class_bind_template_child (widget_class, SitPrintUnixDialog, image_quality_page);
  sit_widget_class_bind_template_child (widget_class, SitPrintUnixDialog, color_table);
  sit_widget_class_bind_template_child (widget_class, SitPrintUnixDialog, color_page);
  sit_widget_class_bind_template_child (widget_class, SitPrintUnixDialog, advanced_vbox);
  sit_widget_class_bind_template_child (widget_class, SitPrintUnixDialog, advanced_page);
  sit_widget_class_bind_template_child (widget_class, SitPrintUnixDialog, extension_point);

  /* SitPrinterOptionWidgets... */
  sit_widget_class_bind_template_child (widget_class, SitPrintUnixDialog, pages_per_sheet);
  sit_widget_class_bind_template_child (widget_class, SitPrintUnixDialog, duplex);
  sit_widget_class_bind_template_child (widget_class, SitPrintUnixDialog, paper_type);
  sit_widget_class_bind_template_child (widget_class, SitPrintUnixDialog, paper_source);
  sit_widget_class_bind_template_child (widget_class, SitPrintUnixDialog, output_tray);
  sit_widget_class_bind_template_child (widget_class, SitPrintUnixDialog, job_prio);
  sit_widget_class_bind_template_child (widget_class, SitPrintUnixDialog, billing_info);
  sit_widget_class_bind_template_child (widget_class, SitPrintUnixDialog, cover_before);
  sit_widget_class_bind_template_child (widget_class, SitPrintUnixDialog, cover_after);
  sit_widget_class_bind_template_child (widget_class, SitPrintUnixDialog, number_up_layout);

  /* Callbacks handled in the UI */
  sit_widget_class_bind_template_callback (widget_class, redraw_page_layout_preview);
  sit_widget_class_bind_template_callback (widget_class, error_dialogs);
  sit_widget_class_bind_template_callback (widget_class, page_range_entry_focus_changed);
  sit_widget_class_bind_template_callback (widget_class, update_page_range_entry_sensitivity);
  sit_widget_class_bind_template_callback (widget_class, update_print_at_entry_sensitivity);
  sit_widget_class_bind_template_callback (widget_class, update_print_at_option);
  sit_widget_class_bind_template_callback (widget_class, update_dialog_from_capabilities);
  sit_widget_class_bind_template_callback (widget_class, update_collate_icon);
  sit_widget_class_bind_template_callback (widget_class, redraw_page_layout_preview);
  sit_widget_class_bind_template_callback (widget_class, update_number_up_layout);
  sit_widget_class_bind_template_callback (widget_class, redraw_page_layout_preview);
}

/* Returns a toplevel SitWindow, or NULL if none */
static SitWindow *
get_toplevel (SitWidget *widget)
{
  SitWidget *toplevel = NULL;

  toplevel = SIT_WIDGET (sit_widget_get_root (widget));
  if (SIT_IS_WINDOW (toplevel))
    return SIT_WINDOW (toplevel);
  else
    return NULL;
}

static void
set_busy_cursor (SitPrintUnixDialog *dialog,
                 gboolean            busy)
{
  SitWidget *widget;
  SitWindow *toplevel;

  toplevel = get_toplevel (SIT_WIDGET (dialog));
  widget = SIT_WIDGET (toplevel);

  if (!toplevel || !sit_widget_get_realized (widget))
    return;

  if (busy)
    sit_widget_set_cursor_from_name (widget, "progress");
  else
    sit_widget_set_cursor (widget, NULL);
}

typedef struct {
  GMainLoop *loop;
  int response;
} ConfirmationData;

static void
on_confirmation_dialog_response (SitWidget *dialog,
                                 int        response,
                                 gpointer   user_data)
{
  ConfirmationData *data = user_data;

  data->response = response;

  g_main_loop_quit (data->loop);

  sit_window_destroy (SIT_WINDOW (dialog));
}

/* This function handles error messages before printing.
 */
static void
error_dialogs (SitPrintUnixDialog *dialog,
               int                 dialog_response_id,
               gpointer            data)
{
  if (dialog != NULL && dialog_response_id == SIT_RESPONSE_OK)
    {
      SitPrinter *printer = sit_print_unix_dialog_get_selected_printer (dialog);

      if (printer != NULL)
        {
          if (dialog->request_details_tag || !sit_printer_is_accepting_jobs (printer))
            {
              g_signal_stop_emission_by_name (dialog, "response");
              return;
            }

          /* Shows overwrite confirmation dialog in the case of printing
           * to file which already exists.
           */
          if (sit_printer_is_virtual (printer))
            {
              SitPrinterOption *option =
                sit_printer_option_set_lookup (dialog->options,
                                               "gtk-main-page-custom-input");

              if (option != NULL &&
                  option->type == SIT_PRINTER_OPTION_TYPE_FILESAVE)
                {
                  GFile *file = g_file_new_for_uri (option->value);

                  if (g_file_query_exists (file, NULL))
                    {
                      SitWidget *message_dialog;
                      SitWindow *toplevel;
                      char *basename;
                      char *dirname;
                      GFile *parent;

                      toplevel = get_toplevel (SIT_WIDGET (dialog));

                      basename = g_file_get_basename (file);
                      parent = g_file_get_parent (file);
                      dirname = g_file_get_parse_name (parent);
                      g_object_unref (parent);

G_GNUC_BEGIN_IGNORE_DEPRECATIONS
                      message_dialog = sit_message_dialog_new (toplevel,
                                                               SIT_DIALOG_MODAL |
                                                               SIT_DIALOG_DESTROY_WITH_PARENT,
                                                               SIT_MESSAGE_QUESTION,
                                                               SIT_BUTTONS_NONE,
                                                               _("A file named “%s” already exists.  Do you want to replace it?"),
                                                               basename);

                      sit_message_dialog_format_secondary_text (SIT_MESSAGE_DIALOG (message_dialog),
                                                                _("The file already exists in “%s”.  Replacing it will "
                                                                "overwrite its contents."),
                                                                dirname);

                      sit_dialog_add_button (SIT_DIALOG (message_dialog),
                                             _("_Cancel"),
                                             SIT_RESPONSE_CANCEL);
                      sit_dialog_add_button (SIT_DIALOG (message_dialog),
                                             _("_Replace"),
                                             SIT_RESPONSE_ACCEPT);
                      sit_dialog_set_default_response (SIT_DIALOG (message_dialog),
                                                       SIT_RESPONSE_ACCEPT);
G_GNUC_END_IGNORE_DEPRECATIONS

                      if (sit_window_has_group (toplevel))
                        sit_window_group_add_window (sit_window_get_group (toplevel),
                                                     SIT_WINDOW (message_dialog));

                      sit_window_present (SIT_WINDOW (message_dialog));

                      /* Block on the confirmation dialog until we have a response,
                       * so that we can stop the "response" signal emission on the
                       * print dialog
                       */
                      ConfirmationData cdata;

                      cdata.loop = g_main_loop_new (NULL, FALSE);
                      cdata.response = 0;

                      g_signal_connect (message_dialog, "response",
                                        G_CALLBACK (on_confirmation_dialog_response),
                                        &cdata);

                      g_main_loop_run (cdata.loop);
                      g_main_loop_unref (cdata.loop);

                      g_free (dirname);
                      g_free (basename);

                      if (cdata.response != SIT_RESPONSE_ACCEPT)
                        g_signal_stop_emission_by_name (dialog, "response");
                    }

                  g_object_unref (file);
                }
            }
        }
    }
}

static char *
get_printer_key (SitPrinter *printer)
{
  return g_strconcat ("", sit_printer_get_name (printer), " ", sit_printer_get_location (printer), NULL);
}

static void
setup_paper_size_item (SitSignalListItemFactory *factory,
                       SitListItem              *item)
{
  SitWidget *label;

  label = sit_label_new ("");
  sit_widget_set_halign (label, SIT_ALIGN_START);
  sit_list_item_set_child (item, label);
}

static void
bind_paper_size_list_item (SitSignalListItemFactory *factory,
                           SitListItem              *item,
                           SitPrintUnixDialog       *self)
{
  SitPageSetup *page_setup;
  SitWidget *label;
  guint pos;
  GListModel *papers;
  GListModel *model;
  gpointer first;

  page_setup = sit_list_item_get_item (item);
  label = sit_list_item_get_child (item);

  pos = sit_list_item_get_position (item);
  papers = sit_drop_down_get_model (SIT_DROP_DOWN (self->paper_size_combo));
  model = sit_flatten_list_model_get_model_for_item (SIT_FLATTEN_LIST_MODEL (papers), pos);
  if (model != G_LIST_MODEL (self->manage_papers_list))
    {
      SitPaperSize *paper_size = sit_page_setup_get_paper_size (page_setup);
      sit_label_set_text (SIT_LABEL (label), sit_paper_size_get_display_name (paper_size));
    }
  else
    sit_label_set_text (SIT_LABEL (label), _("Manage Custom Sizes…"));

  first = g_list_model_get_item (model, 0);
  g_object_unref (first);
  if (pos != 0 &&
      page_setup == SIT_PAGE_SETUP (first))
    sit_widget_add_css_class (sit_widget_get_parent (label), "separator");
  else
    sit_widget_remove_css_class (sit_widget_get_parent (label), "separator");
}

static void
bind_paper_size_item (SitSignalListItemFactory *factory,
                      SitListItem              *item,
                      SitPrintUnixDialog       *self)
{
  SitWidget *label;

  bind_paper_size_list_item (factory, item, self);

  label = sit_list_item_get_child (item);
  sit_widget_remove_css_class (label, "separator-before");
}

static void
sit_print_unix_dialog_init (SitPrintUnixDialog *dialog)
{
  SitWidget *widget;
  GListModel *model;
  GListModel *sorted;
  GListModel *filtered;
  GListModel *selection;
  SitSorter *sorter;
  SitFilter *filter;
  SitStringFilter *filter1;
  SitCustomFilter *filter2;
  SitListItemFactory *factory;
  GListStore *store;
  GListModel *paper_size_list;
  SitPageSetup *page_setup;

  dialog->print_backends = NULL;
  dialog->current_page = -1;
  dialog->number_up_layout_n_option = NULL;
  dialog->number_up_layout_2_option = NULL;

  dialog->page_setup = sit_page_setup_new ();
  dialog->page_setup_set = FALSE;
  dialog->embed_page_setup = FALSE;
  dialog->internal_page_setup_change = FALSE;
  dialog->page_setup_list = g_list_store_new (SIT_TYPE_PAGE_SETUP);
  dialog->custom_paper_list = g_list_store_new (SIT_TYPE_PAGE_SETUP);
  dialog->manage_papers_list = g_list_store_new (SIT_TYPE_PAGE_SETUP);
  page_setup = sit_page_setup_new ();
  g_list_store_append (dialog->manage_papers_list, page_setup);
  g_object_unref (page_setup);

  dialog->support_selection = FALSE;
  dialog->has_selection = FALSE;

  g_type_ensure (SIT_TYPE_PRINTER);
  g_type_ensure (SIT_TYPE_PRINTER_OPTION);
  g_type_ensure (SIT_TYPE_PRINTER_OPTION_SET);
  g_type_ensure (SIT_TYPE_PRINTER_OPTION_WIDGET);

  sit_widget_init_template (SIT_WIDGET (dialog));
  sit_widget_add_css_class (SIT_WIDGET (dialog), "print");

  sit_dialog_set_use_header_bar_from_setting (SIT_DIALOG (dialog));
  sit_dialog_add_buttons (SIT_DIALOG (dialog),
                          _("Pre_view"), SIT_RESPONSE_APPLY,
                          _("_Cancel"), SIT_RESPONSE_CANCEL,
                          _("_Print"), SIT_RESPONSE_OK,
                          NULL);
  sit_dialog_set_default_response (SIT_DIALOG (dialog), SIT_RESPONSE_OK);
  widget = sit_dialog_get_widget_for_response (SIT_DIALOG (dialog), SIT_RESPONSE_OK);
  sit_widget_set_sensitive (widget, FALSE);

  sit_widget_set_visible (dialog->selection_radio, FALSE);
  sit_widget_set_visible (dialog->conflicts_widget, FALSE);

  factory = sit_signal_list_item_factory_new ();
  g_signal_connect (factory, "setup", G_CALLBACK (setup_paper_size_item), dialog);
  g_signal_connect (factory, "bind", G_CALLBACK (bind_paper_size_item), dialog);
  sit_drop_down_set_factory (SIT_DROP_DOWN (dialog->paper_size_combo), factory);
  g_object_unref (factory);

  factory = sit_signal_list_item_factory_new ();
  g_signal_connect (factory, "setup", G_CALLBACK (setup_paper_size_item), dialog);
  g_signal_connect (factory, "bind", G_CALLBACK (bind_paper_size_list_item), dialog);
  sit_drop_down_set_list_factory (SIT_DROP_DOWN (dialog->paper_size_combo), factory);
  g_object_unref (factory);

  store = g_list_store_new (G_TYPE_LIST_MODEL);
  g_list_store_append (store, dialog->page_setup_list);
  g_list_store_append (store, dialog->custom_paper_list);
  g_list_store_append (store, dialog->manage_papers_list);
  paper_size_list = G_LIST_MODEL (sit_flatten_list_model_new (G_LIST_MODEL (store)));
  sit_drop_down_set_model (SIT_DROP_DOWN (dialog->paper_size_combo), paper_size_list);
  g_object_unref (paper_size_list);

  /* Load backends */
  model = load_print_backends (dialog);
  sorter = SIT_SORTER (sit_custom_sorter_new (default_printer_list_sort_func, NULL, NULL));
  sorted = G_LIST_MODEL (sit_sort_list_model_new (model, sorter));

  filter = SIT_FILTER (sit_every_filter_new ());

  filter1 = sit_string_filter_new (
                sit_cclosure_expression_new (G_TYPE_STRING,
                                             NULL, 0, NULL,
                                             G_CALLBACK (get_printer_key),
                                             NULL, NULL));
  sit_string_filter_set_match_mode (filter1, SIT_STRING_FILTER_MATCH_MODE_SUBSTRING);
  sit_string_filter_set_ignore_case (filter1, TRUE);
  sit_multi_filter_append (SIT_MULTI_FILTER (filter), SIT_FILTER (filter1));

  filter2 = sit_custom_filter_new (is_printer_active, dialog, NULL);
  sit_multi_filter_append (SIT_MULTI_FILTER (filter), SIT_FILTER (filter2));

  filtered = G_LIST_MODEL (sit_filter_list_model_new (sorted, filter));

  selection = G_LIST_MODEL (sit_single_selection_new (NULL));
  sit_single_selection_set_autoselect (SIT_SINGLE_SELECTION (selection), FALSE);

  sit_single_selection_set_model (SIT_SINGLE_SELECTION (selection), filtered);

  g_object_unref (filtered);

  sit_column_view_set_model (SIT_COLUMN_VIEW (dialog->printer_list), SIT_SELECTION_MODEL (selection));

  g_signal_connect (selection, "items-changed", G_CALLBACK (printer_added_cb), dialog);
  g_signal_connect_swapped (selection, "notify::selected", G_CALLBACK (selected_printer_changed), dialog);

  g_object_unref (selection);

  sit_print_load_custom_papers (dialog->custom_paper_list);

  sit_drawing_area_set_draw_func (SIT_DRAWING_AREA (dialog->page_layout_preview),
                                  draw_page,
                                  dialog, NULL);
}

static void
sit_print_unix_dialog_constructed (GObject *object)
{
  gboolean use_header;

  G_OBJECT_CLASS (sit_print_unix_dialog_parent_class)->constructed (object);

  g_object_get (object, "use-header-bar", &use_header, NULL);
  if (use_header)
    {
       /* Reorder the preview button */
       SitWidget *button, *parent;
       button = sit_dialog_get_widget_for_response (SIT_DIALOG (object), SIT_RESPONSE_APPLY);
       g_object_ref (button);
       parent = sit_widget_get_ancestor (button, SIT_TYPE_HEADER_BAR);
       sit_box_remove (SIT_BOX (sit_widget_get_parent (button)), button);
       sit_header_bar_pack_end (SIT_HEADER_BAR (parent), button);
       g_object_unref (button);
    }

  update_dialog_from_capabilities (SIT_PRINT_UNIX_DIALOG (object));
}

static void
sit_print_unix_dialog_dispose (GObject *object)
{
  SitPrintUnixDialog *dialog = SIT_PRINT_UNIX_DIALOG (object);

  /* Make sure we don't destroy custom widgets owned by the backends */
  clear_per_printer_ui (dialog);

  G_OBJECT_CLASS (sit_print_unix_dialog_parent_class)->dispose (object);
}

static void
disconnect_printer_details_request (SitPrintUnixDialog *dialog,
                                    gboolean            details_failed)
{
  if (dialog->request_details_tag)
    {
      g_signal_handler_disconnect (dialog->request_details_printer,
                                   dialog->request_details_tag);
      dialog->request_details_tag = 0;
      set_busy_cursor (dialog, FALSE);
      if (details_failed)
        sit_printer_set_state_message (dialog->request_details_printer, _("Getting printer information failed"));
      g_clear_object (&dialog->request_details_printer);
    }
}

static void
sit_print_unix_dialog_finalize (GObject *object)
{
  SitPrintUnixDialog *dialog = SIT_PRINT_UNIX_DIALOG (object);
  GList *iter;

  unschedule_idle_mark_conflicts (dialog);
  disconnect_printer_details_request (dialog, FALSE);

  g_clear_object (&dialog->current_printer);
  g_clear_object (&dialog->options);

  if (dialog->number_up_layout_2_option)
    {
      dialog->number_up_layout_2_option->choices[0] = NULL;
      dialog->number_up_layout_2_option->choices[1] = NULL;
      g_free (dialog->number_up_layout_2_option->choices_display[0]);
      g_free (dialog->number_up_layout_2_option->choices_display[1]);
      dialog->number_up_layout_2_option->choices_display[0] = NULL;
      dialog->number_up_layout_2_option->choices_display[1] = NULL;
      g_object_unref (dialog->number_up_layout_2_option);
      dialog->number_up_layout_2_option = NULL;
    }

  g_clear_object (&dialog->number_up_layout_n_option);
  g_clear_object (&dialog->page_setup);
  g_clear_object (&dialog->initial_settings);
  g_clear_pointer (&dialog->waiting_for_printer, (GDestroyNotify)g_free);
  g_clear_pointer (&dialog->format_for_printer, (GDestroyNotify)g_free);

  for (iter = dialog->print_backends; iter != NULL; iter = iter->next)
    sit_print_backend_destroy (SIT_PRINT_BACKEND (iter->data));
  g_list_free_full (dialog->print_backends, g_object_unref);
  dialog->print_backends = NULL;

  g_clear_object (&dialog->page_setup_list);
  g_clear_object (&dialog->custom_paper_list);
  g_clear_object (&dialog->manage_papers_list);

  G_OBJECT_CLASS (sit_print_unix_dialog_parent_class)->finalize (object);
}

static void
sit_print_unix_dialog_buildable_init (SitBuildableIface *iface)
{
  parent_buildable_iface = g_type_interface_peek_parent (iface);

  iface->get_internal_child = sit_print_unix_dialog_buildable_get_internal_child;
}

static GObject *
sit_print_unix_dialog_buildable_get_internal_child (SitBuildable *buildable,
                                                    SitBuilder   *builder,
                                                    const char   *childname)
{
  SitPrintUnixDialog *dialog = SIT_PRINT_UNIX_DIALOG (buildable);

  if (strcmp (childname, "notebook") == 0)
    return G_OBJECT (dialog->notebook);

  return parent_buildable_iface->get_internal_child (buildable, builder, childname);
}

static void
printer_status_cb (SitPrintBackend    *backend,
                   SitPrinter         *printer,
                   SitPrintUnixDialog *dialog)
{
  GListModel *model;

  /* When the pause state change then we need to update sensitive property
   * of SIT_RESPONSE_OK button inside of selected_printer_changed function.
   */
  selected_printer_changed (dialog);

  model = G_LIST_MODEL (sit_column_view_get_model (SIT_COLUMN_VIEW (dialog->printer_list)));

  if (sit_print_backend_printer_list_is_done (backend) &&
      sit_printer_is_default (printer) &&
      sit_single_selection_get_selected (SIT_SINGLE_SELECTION (model)) == SIT_INVALID_LIST_POSITION)
    set_active_printer (dialog, sit_printer_get_name (printer));
}

static void
printer_added_cb (GListModel         *model,
                  guint               position,
                  guint               removed,
                  guint               added,
                  SitPrintUnixDialog *dialog)
{
  guint i;

  for (i = position; i < position + added; i++)
    {
      SitPrinter *printer = g_list_model_get_item (model, i);

      if (dialog->waiting_for_printer != NULL &&
          strcmp (sit_printer_get_name (printer), dialog->waiting_for_printer) == 0)
        {
          sit_single_selection_set_selected (SIT_SINGLE_SELECTION (model), i);
          g_free (dialog->waiting_for_printer);
          dialog->waiting_for_printer = NULL;
          g_object_unref (printer);
          return;
        }
      else if (is_default_printer (dialog, printer) &&
               sit_single_selection_get_selected (SIT_SINGLE_SELECTION (model)) == SIT_INVALID_LIST_POSITION)
        {
          sit_single_selection_set_selected (SIT_SINGLE_SELECTION (model), i);
          g_object_unref (printer);
          return;
        }

      g_object_unref (printer);
    }
}

static GListModel *
load_print_backends (SitPrintUnixDialog *dialog)
{
  GList *node;
  GListStore *lists;

  lists = g_list_store_new (G_TYPE_LIST_MODEL);

  if (g_module_supported ())
    dialog->print_backends = sit_print_backend_load_modules ();

  for (node = dialog->print_backends; node != NULL; node = node->next)
    {
      SitPrintBackend *backend = node->data;

      g_signal_connect_object (backend, "printer-status-changed",
                               G_CALLBACK (printer_status_cb), G_OBJECT (dialog), 0);
      g_list_store_append (lists, sit_print_backend_get_printers (backend));
    }

  return G_LIST_MODEL (sit_flatten_list_model_new (G_LIST_MODEL (lists)));
}

static void
sit_print_unix_dialog_set_property (GObject      *object,
                                    guint         prop_id,
                                    const GValue *value,
                                    GParamSpec   *pspec)

{
  SitPrintUnixDialog *dialog = SIT_PRINT_UNIX_DIALOG (object);

  switch (prop_id)
    {
    case PROP_PAGE_SETUP:
      sit_print_unix_dialog_set_page_setup (dialog, g_value_get_object (value));
      break;
    case PROP_CURRENT_PAGE:
      sit_print_unix_dialog_set_current_page (dialog, g_value_get_int (value));
      break;
    case PROP_PRINT_SETTINGS:
      sit_print_unix_dialog_set_settings (dialog, g_value_get_object (value));
      break;
    case PROP_MANUAL_CAPABILITIES:
      sit_print_unix_dialog_set_manual_capabilities (dialog, g_value_get_flags (value));
      break;
    case PROP_SUPPORT_SELECTION:
      sit_print_unix_dialog_set_support_selection (dialog, g_value_get_boolean (value));
      break;
    case PROP_HAS_SELECTION:
      sit_print_unix_dialog_set_has_selection (dialog, g_value_get_boolean (value));
      break;
    case PROP_EMBED_PAGE_SETUP:
      sit_print_unix_dialog_set_embed_page_setup (dialog, g_value_get_boolean (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_print_unix_dialog_get_property (GObject    *object,
                                    guint       prop_id,
                                    GValue     *value,
                                    GParamSpec *pspec)
{
  SitPrintUnixDialog *dialog = SIT_PRINT_UNIX_DIALOG (object);

  switch (prop_id)
    {
    case PROP_PAGE_SETUP:
      g_value_set_object (value, dialog->page_setup);
      break;
    case PROP_CURRENT_PAGE:
      g_value_set_int (value, dialog->current_page);
      break;
    case PROP_PRINT_SETTINGS:
      g_value_take_object (value, sit_print_unix_dialog_get_settings (dialog));
      break;
    case PROP_SELECTED_PRINTER:
      g_value_set_object (value, dialog->current_printer);
      break;
    case PROP_MANUAL_CAPABILITIES:
      g_value_set_flags (value, dialog->manual_capabilities);
      break;
    case PROP_SUPPORT_SELECTION:
      g_value_set_boolean (value, dialog->support_selection);
      break;
    case PROP_HAS_SELECTION:
      g_value_set_boolean (value, dialog->has_selection);
      break;
    case PROP_EMBED_PAGE_SETUP:
      g_value_set_boolean (value, dialog->embed_page_setup);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static gboolean
is_printer_active (gpointer item, gpointer data)
{
  SitPrinter *printer = item;
  SitPrintUnixDialog *dialog = data;
  gboolean result;

  result = sit_printer_is_active (printer);

  if (result &&
      dialog->manual_capabilities & (SIT_PRINT_CAPABILITY_GENERATE_PDF |
                                   SIT_PRINT_CAPABILITY_GENERATE_PS))
    {
       /* Check that the printer can handle at least one of the data
        * formats that the application supports.
        */
       result = ((dialog->manual_capabilities & SIT_PRINT_CAPABILITY_GENERATE_PDF) &&
                 sit_printer_accepts_pdf (printer)) ||
                ((dialog->manual_capabilities & SIT_PRINT_CAPABILITY_GENERATE_PS) &&
                 sit_printer_accepts_ps (printer));
    }

  return result;
}

static int
default_printer_list_sort_func (gconstpointer a,
                                gconstpointer b,
                                gpointer      user_data)
{
  SitPrinter *a_printer = (gpointer)a;
  SitPrinter *b_printer = (gpointer)b;
  const char *a_name;
  const char *b_name;

  if (a_printer == NULL && b_printer == NULL)
    return 0;
  else if (a_printer == NULL)
   return 1;
  else if (b_printer == NULL)
   return -1;

  if (sit_printer_is_virtual (a_printer) && sit_printer_is_virtual (b_printer))
    return 0;
  else if (sit_printer_is_virtual (a_printer) && !sit_printer_is_virtual (b_printer))
    return -1;
  else if (!sit_printer_is_virtual (a_printer) && sit_printer_is_virtual (b_printer))
    return 1;

  a_name = sit_printer_get_name (a_printer);
  b_name = sit_printer_get_name (b_printer);

  if (a_name == NULL && b_name == NULL)
    return  0;
  else if (a_name == NULL && b_name != NULL)
    return  1;
  else if (a_name != NULL && b_name == NULL)
    return -1;

  return g_ascii_strcasecmp (a_name, b_name);
}

static SitWidget *
wrap_in_frame (const char *label,
               SitWidget   *child)
{
  SitWidget *box, *label_widget;
  char *bold_text;

  label_widget = sit_label_new (NULL);
  sit_widget_set_halign (label_widget, SIT_ALIGN_START);
  sit_widget_set_valign (label_widget, SIT_ALIGN_CENTER);

  bold_text = g_markup_printf_escaped ("<b>%s</b>", label);
  sit_label_set_markup (SIT_LABEL (label_widget), bold_text);
  g_free (bold_text);

  box = sit_box_new (SIT_ORIENTATION_VERTICAL, 6);
  sit_box_append (SIT_BOX (box), label_widget);

  sit_widget_set_margin_start (child, 12);
  sit_widget_set_halign (child, SIT_ALIGN_FILL);
  sit_widget_set_valign (child, SIT_ALIGN_FILL);

  sit_box_append (SIT_BOX (box), child);

  return box;
}

static gboolean
setup_option (SitPrintUnixDialog     *dialog,
              const char             *option_name,
              SitPrinterOptionWidget *widget)
{
  SitPrinterOption *option;

  option = sit_printer_option_set_lookup (dialog->options, option_name);
  sit_printer_option_widget_set_source (widget, option);

  return option != NULL;
}

static void
add_option_to_extension_point (SitPrinterOption *option,
                               gpointer          data)
{
  SitWidget *extension_point = data;
  SitWidget *widget;

  widget = sit_printer_option_widget_new (option);

  if (sit_printer_option_widget_has_external_label (SIT_PRINTER_OPTION_WIDGET (widget)))
    {
      SitWidget *label, *hbox;

      sit_widget_set_valign (widget, SIT_ALIGN_BASELINE_FILL);

      label = sit_printer_option_widget_get_external_label (SIT_PRINTER_OPTION_WIDGET (widget));
      sit_widget_set_visible (label, TRUE);
      sit_widget_set_halign (label, SIT_ALIGN_START);
      sit_widget_set_valign (label, SIT_ALIGN_BASELINE_FILL);
      sit_label_set_mnemonic_widget (SIT_LABEL (label), widget);

      hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 12);
      sit_widget_set_valign (hbox, SIT_ALIGN_BASELINE_FILL);
      sit_box_append (SIT_BOX (hbox), label);
      sit_box_append (SIT_BOX (hbox), widget);

      sit_box_append (SIT_BOX (extension_point), hbox);
    }
  else
    sit_box_append (SIT_BOX (extension_point), widget);
}

static int
grid_rows (SitGrid *table)
{
  int t0, t1, l, t, w, h;
  SitWidget *c;
  gboolean first;

  t0 = t1 = 0;
  for (c = sit_widget_get_first_child (SIT_WIDGET (table)), first = TRUE;
       c != NULL;
       c  = sit_widget_get_next_sibling (SIT_WIDGET (c)), first = FALSE)
    {
      sit_grid_query_child (table, c, &l, &t, &w, &h);
      if (first)
        {
          t0 = t;
          t1 = t + h;
        }
      else
        {
          if (t < t0)
            t0 = t;
          if (t + h > t1)
            t1 = t + h;
        }
    }

  return t1 - t0;
}

static void
add_option_to_table (SitPrinterOption *option,
                     gpointer          user_data)
{
  SitGrid *table;
  SitWidget *label, *widget;
  guint row;

  table = SIT_GRID (user_data);

  if (g_str_has_prefix (option->name, "gtk-"))
    return;

  row = grid_rows (table);

  widget = sit_printer_option_widget_new (option);

  if (sit_printer_option_widget_has_external_label (SIT_PRINTER_OPTION_WIDGET (widget)))
    {
      label = sit_printer_option_widget_get_external_label (SIT_PRINTER_OPTION_WIDGET (widget));
      sit_widget_set_visible (label, TRUE);

      sit_widget_set_halign (label, SIT_ALIGN_START);
      sit_widget_set_valign (label, SIT_ALIGN_CENTER);
      sit_label_set_mnemonic_widget (SIT_LABEL (label), widget);

      sit_grid_attach (table, label, 0, row - 1, 1, 1);
      sit_grid_attach (table, widget, 1, row - 1, 1, 1);
    }
  else
    sit_grid_attach (table, widget, 0, row - 1, 2, 1);
}

static void
setup_page_table (SitPrinterOptionSet *options,
                  const char          *group,
                  SitWidget           *table,
                  SitWidget           *page)
{
  int nrows;

  sit_printer_option_set_foreach_in_group (options, group,
                                           add_option_to_table,
                                           table);

  nrows = grid_rows (SIT_GRID (table));
  sit_widget_set_visible (page, nrows > 0);
}

static void
update_print_at_option (SitPrintUnixDialog *dialog)
{
  SitPrinterOption *option;

  option = sit_printer_option_set_lookup (dialog->options, "gtk-print-time");

  if (option == NULL)
    return;

  if (dialog->updating_print_at)
    return;

  if (sit_check_button_get_active (SIT_CHECK_BUTTON (dialog->print_at_radio)))
    sit_printer_option_set (option, "at");
  else if (sit_check_button_get_active (SIT_CHECK_BUTTON (dialog->print_hold_radio)))
    sit_printer_option_set (option, "on-hold");
  else
    sit_printer_option_set (option, "now");

  option = sit_printer_option_set_lookup (dialog->options, "gtk-print-time-text");
  if (option != NULL)
    {
      const char *text;

      text = sit_editable_get_text (SIT_EDITABLE (dialog->print_at_entry));
      sit_printer_option_set (option, text);
    }
}


static gboolean
setup_print_at (SitPrintUnixDialog *dialog)
{
  SitPrinterOption *option;

  option = sit_printer_option_set_lookup (dialog->options, "gtk-print-time");

  if (option == NULL)
    {
      sit_check_button_set_active (SIT_CHECK_BUTTON (dialog->print_now_radio), TRUE);
      sit_widget_set_sensitive (dialog->print_at_radio, FALSE);
      sit_widget_set_sensitive (dialog->print_at_entry, FALSE);
      sit_widget_set_sensitive (dialog->print_hold_radio, FALSE);
      sit_editable_set_text (SIT_EDITABLE (dialog->print_at_entry), "");
      return FALSE;
    }

  dialog->updating_print_at = TRUE;

  sit_widget_set_sensitive (dialog->print_at_entry, FALSE);
  sit_widget_set_sensitive (dialog->print_at_radio,
                            sit_printer_option_has_choice (option, "at"));

  sit_widget_set_sensitive (dialog->print_hold_radio,
                            sit_printer_option_has_choice (option, "on-hold"));

  update_print_at_option (dialog);

  if (strcmp (option->value, "at") == 0)
    sit_check_button_set_active (SIT_CHECK_BUTTON (dialog->print_at_radio), TRUE);
  else if (strcmp (option->value, "on-hold") == 0)
    sit_check_button_set_active (SIT_CHECK_BUTTON (dialog->print_hold_radio), TRUE);
  else
    sit_check_button_set_active (SIT_CHECK_BUTTON (dialog->print_now_radio), TRUE);

  option = sit_printer_option_set_lookup (dialog->options, "gtk-print-time-text");
  if (option != NULL)
    sit_editable_set_text (SIT_EDITABLE (dialog->print_at_entry), option->value);

  dialog->updating_print_at = FALSE;

  return TRUE;
}

static void
update_dialog_from_settings (SitPrintUnixDialog *dialog)
{
  GList *groups, *l;
  char *group;
  SitWidget *table, *frame;
  gboolean has_advanced, has_job;
  guint nrows;
  SitWidget *child;

  if (dialog->current_printer == NULL)
    {
       clear_per_printer_ui (dialog);
       sit_widget_set_visible (dialog->job_page, FALSE);
       sit_widget_set_visible (dialog->advanced_page, FALSE);
       sit_widget_set_visible (dialog->image_quality_page, FALSE);
       sit_widget_set_visible (dialog->finishing_page, FALSE);
       sit_widget_set_visible (dialog->color_page, FALSE);
       sit_dialog_set_response_sensitive (SIT_DIALOG (dialog), SIT_RESPONSE_OK, FALSE);

       return;
    }

  setup_option (dialog, "gtk-n-up", dialog->pages_per_sheet);
  setup_option (dialog, "gtk-n-up-layout", dialog->number_up_layout);
  setup_option (dialog, "gtk-duplex", dialog->duplex);
  setup_option (dialog, "gtk-paper-type", dialog->paper_type);
  setup_option (dialog, "gtk-paper-source", dialog->paper_source);
  setup_option (dialog, "gtk-output-tray", dialog->output_tray);

  has_job = FALSE;
  has_job |= setup_option (dialog, "gtk-job-prio", dialog->job_prio);
  has_job |= setup_option (dialog, "gtk-billing-info", dialog->billing_info);
  has_job |= setup_option (dialog, "gtk-cover-before", dialog->cover_before);
  has_job |= setup_option (dialog, "gtk-cover-after", dialog->cover_after);
  has_job |= setup_print_at (dialog);

  sit_widget_set_visible (dialog->job_page, has_job);

  setup_page_table (dialog->options,
                    "ImageQualityPage",
                    dialog->image_quality_table,
                    dialog->image_quality_page);

  setup_page_table (dialog->options,
                    "FinishingPage",
                    dialog->finishing_table,
                    dialog->finishing_page);

  setup_page_table (dialog->options,
                    "ColorPage",
                    dialog->color_table,
                    dialog->color_page);

  sit_printer_option_set_foreach_in_group (dialog->options,
                                           "SitPrintDialogExtension",
                                           add_option_to_extension_point,
                                           dialog->extension_point);

  /* A bit of a hack, keep the last option flush right.
   * This keeps the file format radios from moving as the
   * filename changes.
   */
  child = sit_widget_get_last_child (dialog->extension_point);
  if (child && child != sit_widget_get_first_child (dialog->extension_point))
    sit_widget_set_halign (child, SIT_ALIGN_END);

  /* Put the rest of the groups in the advanced page */
  groups = sit_printer_option_set_get_groups (dialog->options);

  has_advanced = FALSE;
  for (l = groups; l != NULL; l = l->next)
    {
      group = l->data;

      if (group == NULL)
        continue;

      if (strcmp (group, "ImageQualityPage") == 0 ||
          strcmp (group, "ColorPage") == 0 ||
          strcmp (group, "FinishingPage") == 0 ||
          strcmp (group, "SitPrintDialogExtension") == 0)
        continue;

      table = sit_grid_new ();
      sit_grid_set_row_spacing (SIT_GRID (table), 6);
      sit_grid_set_column_spacing (SIT_GRID (table), 12);

      sit_printer_option_set_foreach_in_group (dialog->options,
                                               group,
                                               add_option_to_table,
                                               table);

      nrows = grid_rows (SIT_GRID (table));
      if (nrows == 0)
        {
          g_object_unref (g_object_ref_sink (table));
        }
      else
        {
          has_advanced = TRUE;
          frame = wrap_in_frame (group, table);
          sit_box_append (SIT_BOX (dialog->advanced_vbox), frame);
        }
    }

  sit_widget_set_visible (dialog->advanced_page, has_advanced);

  g_list_free_full (groups, g_free);
}

static void
update_dialog_from_capabilities (SitPrintUnixDialog *dialog)
{
  SitPrintCapabilities caps;
  gboolean can_collate;
  const char *copies;
  SitWidget *button;

  copies = sit_editable_get_text (SIT_EDITABLE (dialog->copies_spin));
  can_collate = (*copies != '\0' && atoi (copies) > 1);

  caps = dialog->manual_capabilities | dialog->printer_capabilities;

  sit_widget_set_sensitive (dialog->page_set_combo,
                            caps & SIT_PRINT_CAPABILITY_PAGE_SET);
  sit_widget_set_sensitive (dialog->copies_spin,
                            caps & SIT_PRINT_CAPABILITY_COPIES);
  sit_widget_set_sensitive (dialog->collate_check,
                            can_collate &&
                            (caps & SIT_PRINT_CAPABILITY_COLLATE));
  sit_widget_set_sensitive (dialog->reverse_check,
                            caps & SIT_PRINT_CAPABILITY_REVERSE);
  sit_widget_set_sensitive (dialog->scale_spin,
                            caps & SIT_PRINT_CAPABILITY_SCALE);
  sit_widget_set_sensitive (SIT_WIDGET (dialog->pages_per_sheet),
                            caps & SIT_PRINT_CAPABILITY_NUMBER_UP);

  button = sit_dialog_get_widget_for_response (SIT_DIALOG (dialog), SIT_RESPONSE_APPLY);
  sit_widget_set_visible (button, (caps & SIT_PRINT_CAPABILITY_PREVIEW) != 0);

  update_collate_icon (NULL, dialog);
}

static gboolean
page_setup_is_equal (SitPageSetup *a,
                     SitPageSetup *b)
{
  return
    sit_paper_size_is_equal (sit_page_setup_get_paper_size (a),
                             sit_page_setup_get_paper_size (b)) &&
    sit_page_setup_get_top_margin (a, SIT_UNIT_MM) == sit_page_setup_get_top_margin (b, SIT_UNIT_MM) &&
    sit_page_setup_get_bottom_margin (a, SIT_UNIT_MM) == sit_page_setup_get_bottom_margin (b, SIT_UNIT_MM) &&
    sit_page_setup_get_left_margin (a, SIT_UNIT_MM) == sit_page_setup_get_left_margin (b, SIT_UNIT_MM) &&
    sit_page_setup_get_right_margin (a, SIT_UNIT_MM) == sit_page_setup_get_right_margin (b, SIT_UNIT_MM);
}

static gboolean
page_setup_is_same_size (SitPageSetup *a,
                         SitPageSetup *b)
{
  return sit_paper_size_is_equal (sit_page_setup_get_paper_size (a),
                                  sit_page_setup_get_paper_size (b));
}

static gboolean
set_paper_size (SitPrintUnixDialog *dialog,
                SitPageSetup       *page_setup,
                gboolean            size_only,
                gboolean            add_item)
{
  GListModel *model;
  SitPageSetup *list_page_setup;
  guint i;

  if (!dialog->internal_page_setup_change)
    return TRUE;

  if (page_setup == NULL)
    return FALSE;

  model = sit_drop_down_get_model (SIT_DROP_DOWN (dialog->paper_size_combo));
  for (i = 0; i < g_list_model_get_n_items (model); i++)
    {
      list_page_setup = g_list_model_get_item (model, i);
      if (list_page_setup == NULL)
        continue;

      if ((size_only && page_setup_is_same_size (page_setup, list_page_setup)) ||
          (!size_only && page_setup_is_equal (page_setup, list_page_setup)))
        {
          sit_drop_down_set_selected (SIT_DROP_DOWN (dialog->paper_size_combo), i);
          sit_drop_down_set_selected (SIT_DROP_DOWN (dialog->orientation_combo),
                                      sit_page_setup_get_orientation (page_setup));
          g_object_unref (list_page_setup);
          return TRUE;
        }

      g_object_unref (list_page_setup);
    }

  if (add_item)
    {
      i = g_list_model_get_n_items (model);
      g_list_store_append (dialog->page_setup_list, page_setup);
      sit_drop_down_set_selected (SIT_DROP_DOWN (dialog->paper_size_combo), i);
      sit_drop_down_set_selected (SIT_DROP_DOWN (dialog->orientation_combo),
                                  sit_page_setup_get_orientation (page_setup));
      return TRUE;
    }

  return FALSE;
}

static void
fill_custom_paper_sizes (SitPrintUnixDialog *dialog)
{
  g_list_store_remove_all (dialog->custom_paper_list);
  sit_print_load_custom_papers (dialog->custom_paper_list);
}

static void
fill_paper_sizes (SitPrintUnixDialog *dialog,
                  SitPrinter         *printer)
{
  GList *list, *l;
  SitPageSetup *page_setup;
  SitPaperSize *paper_size;
  int i;

  g_list_store_remove_all (dialog->page_setup_list);

  if (printer == NULL || (list = sit_printer_list_papers (printer)) == NULL)
    {
      for (i = 0; i < G_N_ELEMENTS (common_paper_sizes); i++)
        {
          page_setup = sit_page_setup_new ();
          paper_size = sit_paper_size_new (common_paper_sizes[i]);
          sit_page_setup_set_paper_size_and_default_margins (page_setup, paper_size);
          sit_paper_size_free (paper_size);
          g_list_store_append (dialog->page_setup_list, page_setup);
          g_object_unref (page_setup);
        }
    }
  else
    {
      for (l = list; l != NULL; l = l->next)
        {
          page_setup = l->data;
          g_list_store_append (dialog->page_setup_list, page_setup);
          g_object_unref (page_setup);
        }
      g_list_free (list);
    }
}

static void
update_paper_sizes (SitPrintUnixDialog *dialog)
{
  SitPageSetup *current_page_setup = NULL;
  SitPrinter   *printer;

  printer = sit_print_unix_dialog_get_selected_printer (dialog);

  fill_paper_sizes (dialog, printer);
  fill_custom_paper_sizes (dialog);

  current_page_setup = sit_page_setup_copy (sit_print_unix_dialog_get_page_setup (dialog));

  if (current_page_setup)
    {
      if (!set_paper_size (dialog, current_page_setup, FALSE, FALSE))
        set_paper_size (dialog, current_page_setup, TRUE, TRUE);

      g_object_unref (current_page_setup);
    }
}

static void
mark_conflicts (SitPrintUnixDialog *dialog)
{
  SitPrinter *printer;
  gboolean have_conflict;

  have_conflict = FALSE;

  printer = dialog->current_printer;

  if (printer)
    {
      g_signal_handler_block (dialog->options, dialog->options_changed_handler);

      sit_printer_option_set_clear_conflicts (dialog->options);
      have_conflict = _sit_printer_mark_conflicts (printer, dialog->options);

      g_signal_handler_unblock (dialog->options, dialog->options_changed_handler);
    }

  sit_widget_set_visible (dialog->conflicts_widget, have_conflict);
}

static gboolean
mark_conflicts_callback (gpointer data)
{
  SitPrintUnixDialog *dialog = data;

  dialog->mark_conflicts_id = 0;

  mark_conflicts (dialog);

  return FALSE;
}

static void
unschedule_idle_mark_conflicts (SitPrintUnixDialog *dialog)
{
  if (dialog->mark_conflicts_id != 0)
    {
      g_source_remove (dialog->mark_conflicts_id);
      dialog->mark_conflicts_id = 0;
    }
}

static void
schedule_idle_mark_conflicts (SitPrintUnixDialog *dialog)
{
  if (dialog->mark_conflicts_id != 0)
    return;

  dialog->mark_conflicts_id = g_idle_add (mark_conflicts_callback, dialog);
  g_source_set_static_name (g_main_context_find_source_by_id (NULL, dialog->mark_conflicts_id),
                            "[gtk] mark_conflicts_callback");
}

static void
options_changed_cb (SitPrintUnixDialog *dialog)
{
  schedule_idle_mark_conflicts (dialog);

  g_free (dialog->waiting_for_printer);
  dialog->waiting_for_printer = NULL;
}

static void
clear_per_printer_ui (SitPrintUnixDialog *dialog)
{
  SitWidget *child;

  if (dialog->finishing_table == NULL)
    return;

  while ((child = sit_widget_get_first_child (dialog->finishing_table)))
    sit_grid_remove (SIT_GRID (dialog->finishing_table), child);
  while ((child = sit_widget_get_first_child (dialog->image_quality_table)))
    sit_grid_remove (SIT_GRID (dialog->image_quality_table), child);
  while ((child = sit_widget_get_first_child (dialog->color_table)))
    sit_grid_remove (SIT_GRID (dialog->color_table), child);
  while ((child = sit_widget_get_first_child (dialog->advanced_vbox)))
    sit_box_remove (SIT_BOX (dialog->advanced_vbox), child);
  while ((child = sit_widget_get_first_child (dialog->extension_point)))
    sit_box_remove (SIT_BOX (dialog->extension_point), child);
}

static void
printer_details_acquired (SitPrinter         *printer,
                          gboolean            success,
                          SitPrintUnixDialog *dialog)
{
  disconnect_printer_details_request (dialog, !success);

  if (success)
    selected_printer_changed (dialog);
}

static void
selected_printer_changed (SitPrintUnixDialog *dialog)
{
  GListModel *model = G_LIST_MODEL (sit_column_view_get_model (SIT_COLUMN_VIEW (dialog->printer_list)));
  SitPrinter *printer;

  /* Whenever the user selects a printer we stop looking for
   * the printer specified in the initial settings
   */
  if (dialog->waiting_for_printer &&
      !dialog->internal_printer_change)
    {
      g_free (dialog->waiting_for_printer);
      dialog->waiting_for_printer = NULL;
    }

  disconnect_printer_details_request (dialog, FALSE);

  printer = sit_single_selection_get_selected_item (SIT_SINGLE_SELECTION (model));

  /* sets SIT_RESPONSE_OK button sensitivity depending on whether the printer
   * accepts/rejects jobs
   */
  if (printer != NULL)
    {
      if (!sit_printer_is_accepting_jobs (printer))
        sit_dialog_set_response_sensitive (SIT_DIALOG (dialog), SIT_RESPONSE_OK, FALSE);
      else if (dialog->current_printer == printer && sit_printer_has_details (printer))
        sit_dialog_set_response_sensitive (SIT_DIALOG (dialog), SIT_RESPONSE_OK, TRUE);
    }

  if (printer != NULL && !sit_printer_has_details (printer))
    {
      sit_dialog_set_response_sensitive (SIT_DIALOG (dialog), SIT_RESPONSE_OK, FALSE);
      dialog->request_details_tag = g_signal_connect (printer, "details-acquired",
                                                      G_CALLBACK (printer_details_acquired), dialog);

      dialog->request_details_printer = g_object_ref (printer);
      set_busy_cursor (dialog, TRUE);
      sit_printer_set_state_message (printer, _("Getting printer information…"));
      sit_printer_request_details (printer);
      return;
    }

  if (printer == dialog->current_printer)
    return;

  if (dialog->options)
    {
      g_clear_object (&dialog->options);
      clear_per_printer_ui (dialog);
    }

  g_clear_object (&dialog->current_printer);
  dialog->printer_capabilities = 0;

  if (printer != NULL && sit_printer_is_accepting_jobs (printer))
    sit_dialog_set_response_sensitive (SIT_DIALOG (dialog), SIT_RESPONSE_OK, TRUE);
  dialog->current_printer = g_object_ref (printer);

  if (printer != NULL)
    {
      if (!dialog->page_setup_set)
        {
          /* if no explicit page setup has been set, use the printer default */
          SitPageSetup *page_setup;

          page_setup = sit_printer_get_default_page_size (printer);

          if (!page_setup)
            page_setup = sit_page_setup_new ();

          if (page_setup && dialog->page_setup)
            sit_page_setup_set_orientation (page_setup, sit_page_setup_get_orientation (dialog->page_setup));

          g_clear_object (&dialog->page_setup);
          dialog->page_setup = page_setup; /* transfer ownership */
        }

      dialog->printer_capabilities = sit_printer_get_capabilities (printer);
      dialog->options = _sit_printer_get_options (printer,
                                                dialog->initial_settings,
                                                dialog->page_setup,
                                                dialog->manual_capabilities);

      dialog->options_changed_handler =
        g_signal_connect_swapped (dialog->options, "changed", G_CALLBACK (options_changed_cb), dialog);
      schedule_idle_mark_conflicts (dialog);
    }

  update_dialog_from_settings (dialog);
  update_dialog_from_capabilities (dialog);

  dialog->internal_page_setup_change = TRUE;
  update_paper_sizes (dialog);
  dialog->internal_page_setup_change = FALSE;

  g_object_notify (G_OBJECT (dialog), "selected-printer");
}

static void
update_collate_icon (SitToggleButton    *toggle_button,
                     SitPrintUnixDialog *dialog)
{
  gboolean collate;
  gboolean reverse;
  int copies;

  collate = dialog_get_collate (dialog);
  reverse = dialog_get_reverse (dialog);
  copies = dialog_get_n_copies (dialog);

  if (collate)
    {
      sit_page_thumbnail_set_page_num (SIT_PAGE_THUMBNAIL (dialog->page_a1), reverse ? 1 : 2);
      sit_page_thumbnail_set_page_num (SIT_PAGE_THUMBNAIL (dialog->page_a2), reverse ? 2 : 1);
      sit_page_thumbnail_set_page_num (SIT_PAGE_THUMBNAIL (dialog->page_b1), reverse ? 1 : 2);
      sit_page_thumbnail_set_page_num (SIT_PAGE_THUMBNAIL (dialog->page_b2), reverse ? 2 : 1);
    }
  else
    {
      sit_page_thumbnail_set_page_num (SIT_PAGE_THUMBNAIL (dialog->page_a1), reverse ? 2 : 1);
      sit_page_thumbnail_set_page_num (SIT_PAGE_THUMBNAIL (dialog->page_a2), reverse ? 2 : 1);
      sit_page_thumbnail_set_page_num (SIT_PAGE_THUMBNAIL (dialog->page_b1), reverse ? 1 : 2);
      sit_page_thumbnail_set_page_num (SIT_PAGE_THUMBNAIL (dialog->page_b2), reverse ? 1 : 2);
    }

  sit_widget_set_visible (dialog->page_b1, copies > 1);
  sit_widget_set_visible (dialog->page_b2, copies > 1);
}

static gboolean
page_range_entry_focus_changed (SitWidget          *entry,
                                GParamSpec         *pspec,
                                SitPrintUnixDialog *dialog)
{
  if (sit_widget_has_focus (entry))
    sit_check_button_set_active (SIT_CHECK_BUTTON (dialog->page_range_radio), TRUE);

  return FALSE;
}

static void
update_page_range_entry_sensitivity (SitWidget *button,
				     SitPrintUnixDialog *dialog)
{
  gboolean active;

  active = sit_check_button_get_active (SIT_CHECK_BUTTON (button));

  if (active)
    sit_widget_grab_focus (dialog->page_range_entry);
}

static void
update_print_at_entry_sensitivity (SitWidget *button,
				   SitPrintUnixDialog *dialog)
{
  gboolean active;

  active = sit_check_button_get_active (SIT_CHECK_BUTTON (button));

  sit_widget_set_sensitive (dialog->print_at_entry, active);

  if (active)
    sit_widget_grab_focus (dialog->print_at_entry);
}

static gboolean
is_range_separator (char c)
{
  return (c == ',' || c == ';' || c == ':');
}

static SitPageRange *
dialog_get_page_ranges (SitPrintUnixDialog *dialog,
                        int                *n_ranges_out)
{
  int i, n_ranges;
  const char *text, *p;
  char *next;
  SitPageRange *ranges;
  int start, end;

  text = sit_editable_get_text (SIT_EDITABLE (dialog->page_range_entry));

  if (*text == 0)
    {
      *n_ranges_out = 0;
      return NULL;
    }

  n_ranges = 1;
  p = text;
  while (*p)
    {
      if (is_range_separator (*p))
        n_ranges++;
      p++;
    }

  ranges = g_new0 (SitPageRange, n_ranges);

  i = 0;
  p = text;
  while (*p)
    {
      while (isspace (*p)) p++;

      if (*p == '-')
        {
          /* a half-open range like -2 */
          start = 1;
        }
      else
        {
          start = (int)strtol (p, &next, 10);
          if (start < 1)
            start = 1;
          p = next;
        }

      end = start;

      while (isspace (*p)) p++;

      if (*p == '-')
        {
          p++;
          end = (int)strtol (p, &next, 10);
          if (next == p) /* a half-open range like 2- */
            end = 0;
          else if (end < start)
            end = start;
        }

      ranges[i].start = start - 1;
      ranges[i].end = end - 1;
      i++;

      /* Skip until end or separator */
      while (*p && !is_range_separator (*p))
        p++;

      /* if not at end, skip separator */
      if (*p)
        p++;
    }

  *n_ranges_out = i;

  return ranges;
}

static void
dialog_set_page_ranges (SitPrintUnixDialog *dialog,
                        SitPageRange       *ranges,
                        int                 n_ranges)
{
  int i;
  GString *s = g_string_new (NULL);

  for (i = 0; i < n_ranges; i++)
    {
      g_string_append_printf (s, "%d", ranges[i].start + 1);
      if (ranges[i].end > ranges[i].start)
        g_string_append_printf (s, "-%d", ranges[i].end + 1);
      else if (ranges[i].end == -1)
        g_string_append (s, "-");

      if (i != n_ranges - 1)
        g_string_append (s, ",");
    }

  sit_editable_set_text (SIT_EDITABLE (dialog->page_range_entry), s->str);

  g_string_free (s, TRUE);
}

static SitPrintPages
dialog_get_print_pages (SitPrintUnixDialog *dialog)
{
  if (sit_check_button_get_active (SIT_CHECK_BUTTON (dialog->all_pages_radio)))
    return SIT_PRINT_PAGES_ALL;
  else if (sit_check_button_get_active (SIT_CHECK_BUTTON (dialog->current_page_radio)))
    return SIT_PRINT_PAGES_CURRENT;
  else if (sit_check_button_get_active (SIT_CHECK_BUTTON (dialog->selection_radio)))
    return SIT_PRINT_PAGES_SELECTION;
  else
    return SIT_PRINT_PAGES_RANGES;
}

static void
dialog_set_print_pages (SitPrintUnixDialog *dialog,
                        SitPrintPages       pages)
{
  if (pages == SIT_PRINT_PAGES_RANGES)
    sit_check_button_set_active (SIT_CHECK_BUTTON (dialog->page_range_radio), TRUE);
  else if (pages == SIT_PRINT_PAGES_CURRENT)
    sit_check_button_set_active (SIT_CHECK_BUTTON (dialog->current_page_radio), TRUE);
  else if (pages == SIT_PRINT_PAGES_SELECTION)
    sit_check_button_set_active (SIT_CHECK_BUTTON (dialog->selection_radio), TRUE);
  else
    sit_check_button_set_active (SIT_CHECK_BUTTON (dialog->all_pages_radio), TRUE);
}

static double
dialog_get_scale (SitPrintUnixDialog *dialog)
{
  if (sit_widget_is_sensitive (dialog->scale_spin))
    return sit_spin_button_get_value (SIT_SPIN_BUTTON (dialog->scale_spin));
  else
    return 100.0;
}

static void
dialog_set_scale (SitPrintUnixDialog *dialog,
                  double              val)
{
  sit_spin_button_set_value (SIT_SPIN_BUTTON (dialog->scale_spin), val);
}

static SitPageSet
dialog_get_page_set (SitPrintUnixDialog *dialog)
{
  if (sit_widget_is_sensitive (dialog->page_set_combo))
    return (SitPageSet)sit_drop_down_get_selected (SIT_DROP_DOWN (dialog->page_set_combo));
  else
    return SIT_PAGE_SET_ALL;
}

static void
dialog_set_page_set (SitPrintUnixDialog *dialog,
                     SitPageSet          val)
{
  sit_drop_down_set_selected (SIT_DROP_DOWN (dialog->page_set_combo), (guint)val);
}

static int
dialog_get_n_copies (SitPrintUnixDialog *dialog)
{
  SitAdjustment *adjustment;
  const char *text;
  char *endptr = NULL;
  int n_copies;

  adjustment = sit_spin_button_get_adjustment (SIT_SPIN_BUTTON (dialog->copies_spin));

  text = sit_editable_get_text (SIT_EDITABLE (dialog->copies_spin));
  n_copies = g_ascii_strtoull (text, &endptr, 0);

  if (sit_widget_is_sensitive (dialog->copies_spin))
    {
      if (n_copies != 0 && endptr != text && (endptr != NULL && endptr[0] == '\0') &&
          n_copies >= sit_adjustment_get_lower (adjustment) &&
          n_copies <= sit_adjustment_get_upper (adjustment))
        {
          return n_copies;
        }

      return sit_spin_button_get_value_as_int (SIT_SPIN_BUTTON (dialog->copies_spin));
    }

  return 1;
}

static void
dialog_set_n_copies (SitPrintUnixDialog *dialog,
                     int                 n_copies)
{
  sit_spin_button_set_value (SIT_SPIN_BUTTON (dialog->copies_spin), n_copies);
}

static gboolean
dialog_get_collate (SitPrintUnixDialog *dialog)
{
  if (sit_widget_is_sensitive (dialog->collate_check))
    return sit_check_button_get_active (SIT_CHECK_BUTTON (dialog->collate_check));
  return TRUE;
}

static void
dialog_set_collate (SitPrintUnixDialog *dialog,
                    gboolean            collate)
{
  sit_check_button_set_active (SIT_CHECK_BUTTON (dialog->collate_check), collate);
}

static gboolean
dialog_get_reverse (SitPrintUnixDialog *dialog)
{
  if (sit_widget_is_sensitive (dialog->reverse_check))
    return sit_check_button_get_active (SIT_CHECK_BUTTON (dialog->reverse_check));
  return FALSE;
}

static void
dialog_set_reverse (SitPrintUnixDialog *dialog,
                    gboolean            reverse)
{
  sit_check_button_set_active (SIT_CHECK_BUTTON (dialog->reverse_check), reverse);
}

static int
dialog_get_pages_per_sheet (SitPrintUnixDialog *dialog)
{
  const char *val;
  int num;

  val = sit_printer_option_widget_get_value (dialog->pages_per_sheet);

  num = 1;

  if (val)
    {
      num = atoi(val);
      if (num < 1)
        num = 1;
    }

  return num;
}

static SitNumberUpLayout
dialog_get_number_up_layout (SitPrintUnixDialog *dialog)
{
  SitPrintCapabilities       caps;
  SitNumberUpLayout          layout;
  const char                *val;
  GEnumClass                *enum_class;
  GEnumValue                *enum_value;

  val = sit_printer_option_widget_get_value (dialog->number_up_layout);

  caps = dialog->manual_capabilities | dialog->printer_capabilities;

  if ((caps & SIT_PRINT_CAPABILITY_NUMBER_UP_LAYOUT) == 0)
    return SIT_NUMBER_UP_LAYOUT_LEFT_TO_RIGHT_TOP_TO_BOTTOM;

  if (sit_widget_get_direction (SIT_WIDGET (dialog)) == SIT_TEXT_DIR_LTR)
    layout = SIT_NUMBER_UP_LAYOUT_LEFT_TO_RIGHT_TOP_TO_BOTTOM;
  else
    layout = SIT_NUMBER_UP_LAYOUT_RIGHT_TO_LEFT_TOP_TO_BOTTOM;

  if (val == NULL)
    return layout;

  if (val[0] == '\0' && dialog->options)
    {
      SitPrinterOption *option = sit_printer_option_set_lookup (dialog->options, "gtk-n-up-layout");
      if (option)
        val = option->value;
    }

  enum_class = g_type_class_ref (SIT_TYPE_NUMBER_UP_LAYOUT);
  enum_value = g_enum_get_value_by_nick (enum_class, val);
  if (enum_value)
    layout = enum_value->value;
  g_type_class_unref (enum_class);

  return layout;
}

static void
draw_page (SitDrawingArea *da,
           cairo_t        *cr,
           int             width,
           int             height,
           gpointer        data)
{
  SitWidget *widget = SIT_WIDGET (da);
  SitPrintUnixDialog *dialog = SIT_PRINT_UNIX_DIALOG (data);
  double ratio;
  int w, h, tmp;
  int pages_x, pages_y, i, x, y, layout_w, layout_h;
  double page_width, page_height;
  SitPageOrientation orientation;
  gboolean landscape;
  PangoLayout *layout;
  PangoFontDescription *font;
  char *text;
  GdkRGBA color;
  SitNumberUpLayout number_up_layout;
  int start_x, end_x, start_y, end_y;
  int dx, dy;
  gboolean horizontal;
  SitPageSetup *page_setup;
  double paper_width, paper_height;
  double pos_x, pos_y;
  int pages_per_sheet;
  gboolean ltr = TRUE;

  orientation = sit_page_setup_get_orientation (dialog->page_setup);
  landscape =
    (orientation == SIT_PAGE_ORIENTATION_LANDSCAPE) ||
    (orientation == SIT_PAGE_ORIENTATION_REVERSE_LANDSCAPE);

  number_up_layout = dialog_get_number_up_layout (dialog);

  cairo_save (cr);

  page_setup = sit_print_unix_dialog_get_page_setup (dialog);

  if (page_setup != NULL)
    {
      if (!landscape)
        {
          paper_width = sit_page_setup_get_paper_width (page_setup, SIT_UNIT_MM);
          paper_height = sit_page_setup_get_paper_height (page_setup, SIT_UNIT_MM);
        }
      else
        {
          paper_width = sit_page_setup_get_paper_height (page_setup, SIT_UNIT_MM);
          paper_height = sit_page_setup_get_paper_width (page_setup, SIT_UNIT_MM);
        }

      if (paper_width < paper_height)
        {
          h = EXAMPLE_PAGE_AREA_SIZE - 3;
          w = (paper_height != 0) ? h * paper_width / paper_height : 0;
        }
      else
        {
          w = EXAMPLE_PAGE_AREA_SIZE - 3;
          h = (paper_width != 0) ? w * paper_height / paper_width : 0;
        }

      if (paper_width == 0)
        w = 0;

      if (paper_height == 0)
        h = 0;
    }
  else
    {
      ratio = G_SQRT2;
      w = (EXAMPLE_PAGE_AREA_SIZE - 3) / ratio;
      h = EXAMPLE_PAGE_AREA_SIZE - 3;
    }

  pages_per_sheet = dialog_get_pages_per_sheet (dialog);
  switch (pages_per_sheet)
    {
    default:
    case 1:
      pages_x = 1; pages_y = 1;
      break;
    case 2:
      landscape = !landscape;
      pages_x = 1; pages_y = 2;
      break;
    case 4:
      pages_x = 2; pages_y = 2;
      break;
    case 6:
      landscape = !landscape;
      pages_x = 2; pages_y = 3;
      break;
    case 9:
      pages_x = 3; pages_y = 3;
      break;
    case 16:
      pages_x = 4; pages_y = 4;
      break;
    }

  if (landscape)
    {
      tmp = w;
      w = h;
      h = tmp;

      tmp = pages_x;
      pages_x = pages_y;
      pages_y = tmp;
    }

  sit_widget_get_color (dialog->page_a1, &color);

  pos_x = (width - w) / 2;
  pos_y = (height - h) / 2 - 10;
  cairo_translate (cr, pos_x, pos_y);

  cairo_rectangle (cr, 1, 1, w, h);
  cairo_set_source_rgba (cr, 1, 1, 1, 1);
  cairo_fill_preserve (cr);
  cairo_set_source_rgba (cr, 0.5, 0.5, 0.5, 0.5);
  cairo_set_line_width (cr, 1.0);
  cairo_stroke (cr);

  i = 1;

  page_width = (double)w / pages_x;
  page_height = (double)h / pages_y;

  layout  = pango_cairo_create_layout (cr);

  font = pango_font_description_new ();
  pango_font_description_set_family (font, "sans");

  if (page_height > 0)
    pango_font_description_set_absolute_size (font, page_height * 0.4 * PANGO_SCALE);
  else
    pango_font_description_set_absolute_size (font, 1);

  pango_layout_set_font_description (layout, font);
  pango_font_description_free (font);

  pango_layout_set_width (layout, page_width * PANGO_SCALE);
  pango_layout_set_alignment (layout, PANGO_ALIGN_CENTER);

  switch (number_up_layout)
    {
      default:
      case SIT_NUMBER_UP_LAYOUT_LEFT_TO_RIGHT_TOP_TO_BOTTOM:
        start_x = 0;
        end_x = pages_x - 1;
        start_y = 0;
        end_y = pages_y - 1;
        dx = 1;
        dy = 1;
        horizontal = TRUE;
        break;
      case SIT_NUMBER_UP_LAYOUT_LEFT_TO_RIGHT_BOTTOM_TO_TOP:
        start_x = 0;
        end_x = pages_x - 1;
        start_y = pages_y - 1;
        end_y = 0;
        dx = 1;
        dy = - 1;
        horizontal = TRUE;
        break;
      case SIT_NUMBER_UP_LAYOUT_RIGHT_TO_LEFT_TOP_TO_BOTTOM:
        start_x = pages_x - 1;
        end_x = 0;
        start_y = 0;
        end_y = pages_y - 1;
        dx = - 1;
        dy = 1;
        horizontal = TRUE;
        break;
      case SIT_NUMBER_UP_LAYOUT_RIGHT_TO_LEFT_BOTTOM_TO_TOP:
        start_x = pages_x - 1;
        end_x = 0;
        start_y = pages_y - 1;
        end_y = 0;
        dx = - 1;
        dy = - 1;
        horizontal = TRUE;
        break;
      case SIT_NUMBER_UP_LAYOUT_TOP_TO_BOTTOM_LEFT_TO_RIGHT:
        start_x = 0;
        end_x = pages_x - 1;
        start_y = 0;
        end_y = pages_y - 1;
        dx = 1;
        dy = 1;
        horizontal = FALSE;
        break;
      case SIT_NUMBER_UP_LAYOUT_TOP_TO_BOTTOM_RIGHT_TO_LEFT:
        start_x = pages_x - 1;
        end_x = 0;
        start_y = 0;
        end_y = pages_y - 1;
        dx = - 1;
        dy = 1;
        horizontal = FALSE;
        break;
      case SIT_NUMBER_UP_LAYOUT_BOTTOM_TO_TOP_LEFT_TO_RIGHT:
        start_x = 0;
        end_x = pages_x - 1;
        start_y = pages_y - 1;
        end_y = 0;
        dx = 1;
        dy = - 1;
        horizontal = FALSE;
        break;
      case SIT_NUMBER_UP_LAYOUT_BOTTOM_TO_TOP_RIGHT_TO_LEFT:
        start_x = pages_x - 1;
        end_x = 0;
        start_y = pages_y - 1;
        end_y = 0;
        dx = - 1;
        dy = - 1;
        horizontal = FALSE;
        break;
    }

  gdk_cairo_set_source_rgba (cr, &color);
  if (horizontal)
    for (y = start_y; y != end_y + dy; y += dy)
      {
        for (x = start_x; x != end_x + dx; x += dx)
          {
            text = g_strdup_printf ("%d", i++);
            pango_layout_set_text (layout, text, -1);
            g_free (text);
            pango_layout_get_size (layout, &layout_w, &layout_h);
            cairo_save (cr);
            cairo_translate (cr,
                             x * page_width,
                             y * page_height + (page_height - layout_h / 1024.0) / 2);

            pango_cairo_show_layout (cr, layout);
            cairo_restore (cr);
          }
      }
  else
    for (x = start_x; x != end_x + dx; x += dx)
      {
        for (y = start_y; y != end_y + dy; y += dy)
          {
            text = g_strdup_printf ("%d", i++);
            pango_layout_set_text (layout, text, -1);
            g_free (text);
            pango_layout_get_size (layout, &layout_w, &layout_h);
            cairo_save (cr);
            cairo_translate (cr,
                             x * page_width,
                             y * page_height + (page_height - layout_h / 1024.0) / 2);

            pango_cairo_show_layout (cr, layout);
            cairo_restore (cr);
          }
      }

  g_object_unref (layout);

  sit_widget_get_color (widget, &color);

  if (page_setup != NULL)
    {
      PangoContext *pango_c = NULL;
      PangoFontDescription *pango_f = NULL;
      int font_size = 12 * PANGO_SCALE;

      pos_x += 1;
      pos_y += 1;

      if (pages_per_sheet == 2 || pages_per_sheet == 6)
        {
          paper_width = sit_page_setup_get_paper_height (page_setup, _sit_print_get_default_user_units ());
          paper_height = sit_page_setup_get_paper_width (page_setup, _sit_print_get_default_user_units ());
        }
      else
        {
          paper_width = sit_page_setup_get_paper_width (page_setup, _sit_print_get_default_user_units ());
          paper_height = sit_page_setup_get_paper_height (page_setup, _sit_print_get_default_user_units ());
        }

      cairo_restore (cr);
      cairo_save (cr);

      layout = pango_cairo_create_layout (cr);

      font = pango_font_description_new ();
      pango_font_description_set_family (font, "sans");

      pango_c = sit_widget_get_pango_context (widget);
      if (pango_c != NULL)
        {
          pango_f = pango_context_get_font_description (pango_c);
          if (pango_f != NULL)
            font_size = pango_font_description_get_size (pango_f);
        }

      pango_font_description_set_size (font, font_size);
      pango_layout_set_font_description (layout, font);
      pango_font_description_free (font);

      pango_layout_set_width (layout, -1);
      pango_layout_set_alignment (layout, PANGO_ALIGN_CENTER);

      if (_sit_print_get_default_user_units () == SIT_UNIT_MM)
        text = g_strdup_printf ("%.1f mm", paper_height);
      else
        text = g_strdup_printf ("%.2f inch", paper_height);

      pango_layout_set_text (layout, text, -1);
      g_free (text);
      pango_layout_get_size (layout, &layout_w, &layout_h);

      ltr = sit_widget_get_direction (SIT_WIDGET (dialog)) == SIT_TEXT_DIR_LTR;

      if (ltr)
        cairo_translate (cr, pos_x - layout_w / PANGO_SCALE - 2 * RULER_DISTANCE,
                             (height - layout_h / PANGO_SCALE) / 2);
      else
        cairo_translate (cr, pos_x + w + 2 * RULER_DISTANCE,
                             (height - layout_h / PANGO_SCALE) / 2);

      gdk_cairo_set_source_rgba (cr, &color);
      pango_cairo_show_layout (cr, layout);

      cairo_restore (cr);
      cairo_save (cr);

      if (_sit_print_get_default_user_units () == SIT_UNIT_MM)
        text = g_strdup_printf ("%.1f mm", paper_width);
      else
        text = g_strdup_printf ("%.2f inch", paper_width);

      pango_layout_set_text (layout, text, -1);
      g_free (text);
      pango_layout_get_size (layout, &layout_w, &layout_h);

      cairo_translate (cr, (width - layout_w / PANGO_SCALE) / 2,
                           pos_y + h + 2 * RULER_DISTANCE);

      gdk_cairo_set_source_rgba (cr, &color);
      pango_cairo_show_layout (cr, layout);

      g_object_unref (layout);

      cairo_restore (cr);

      cairo_set_line_width (cr, 1);

      gdk_cairo_set_source_rgba (cr, &color);

      if (ltr)
        {
          cairo_move_to (cr, pos_x - RULER_DISTANCE, pos_y);
          cairo_line_to (cr, pos_x - RULER_DISTANCE, pos_y + h);
          cairo_stroke (cr);

          cairo_move_to (cr, pos_x - RULER_DISTANCE - RULER_RADIUS, pos_y - 0.5);
          cairo_line_to (cr, pos_x - RULER_DISTANCE + RULER_RADIUS, pos_y - 0.5);
          cairo_stroke (cr);

          cairo_move_to (cr, pos_x - RULER_DISTANCE - RULER_RADIUS, pos_y + h + 0.5);
          cairo_line_to (cr, pos_x - RULER_DISTANCE + RULER_RADIUS, pos_y + h + 0.5);
          cairo_stroke (cr);
        }
      else
        {
          cairo_move_to (cr, pos_x + w + RULER_DISTANCE, pos_y);
          cairo_line_to (cr, pos_x + w + RULER_DISTANCE, pos_y + h);
          cairo_stroke (cr);

          cairo_move_to (cr, pos_x + w + RULER_DISTANCE - RULER_RADIUS, pos_y - 0.5);
          cairo_line_to (cr, pos_x + w + RULER_DISTANCE + RULER_RADIUS, pos_y - 0.5);
          cairo_stroke (cr);

          cairo_move_to (cr, pos_x + w + RULER_DISTANCE - RULER_RADIUS, pos_y + h + 0.5);
          cairo_line_to (cr, pos_x + w + RULER_DISTANCE + RULER_RADIUS, pos_y + h + 0.5);
          cairo_stroke (cr);
        }

      cairo_move_to (cr, pos_x, pos_y + h + RULER_DISTANCE);
      cairo_line_to (cr, pos_x + w, pos_y + h + RULER_DISTANCE);
      cairo_stroke (cr);

      cairo_move_to (cr, pos_x - 0.5, pos_y + h + RULER_DISTANCE - RULER_RADIUS);
      cairo_line_to (cr, pos_x - 0.5, pos_y + h + RULER_DISTANCE + RULER_RADIUS);
      cairo_stroke (cr);

      cairo_move_to (cr, pos_x + w + 0.5, pos_y + h + RULER_DISTANCE - RULER_RADIUS);
      cairo_line_to (cr, pos_x + w + 0.5, pos_y + h + RULER_DISTANCE + RULER_RADIUS);
      cairo_stroke (cr);
    }
}

static void
redraw_page_layout_preview (SitPrintUnixDialog *dialog)
{
  if (dialog->page_layout_preview)
    sit_widget_queue_draw (dialog->page_layout_preview);
}

static void
update_number_up_layout (SitPrintUnixDialog *dialog)
{
  SitPrintCapabilities       caps;
  SitPrinterOptionSet       *set;
  SitNumberUpLayout          layout;
  SitPrinterOption          *option;
  SitPrinterOption          *old_option;
  SitPageOrientation         page_orientation;

  set = dialog->options;

  caps = dialog->manual_capabilities | dialog->printer_capabilities;

  if (caps & SIT_PRINT_CAPABILITY_NUMBER_UP_LAYOUT)
    {
      if (dialog->number_up_layout_n_option == NULL)
        {
          dialog->number_up_layout_n_option = sit_printer_option_set_lookup (set, "gtk-n-up-layout");
          if (dialog->number_up_layout_n_option == NULL)
            {
              const char *n_up_layout[] = { "lrtb", "lrbt", "rltb", "rlbt", "tblr", "tbrl", "btlr", "btrl" };
               /* Translators: These strings name the possible arrangements of
                * multiple pages on a sheet when printing (same as in sitprintbackendcups.c)
                */
              const char *n_up_layout_display[] = { N_("Left to right, top to bottom"), N_("Left to right, bottom to top"),
                                                    N_("Right to left, top to bottom"), N_("Right to left, bottom to top"),
                                                    N_("Top to bottom, left to right"), N_("Top to bottom, right to left"),
                                                    N_("Bottom to top, left to right"), N_("Bottom to top, right to left") };
              int i;

              dialog->number_up_layout_n_option = sit_printer_option_new ("gtk-n-up-layout",
                                                                        _("Page Ordering"),
                                                                        SIT_PRINTER_OPTION_TYPE_PICKONE);
              sit_printer_option_allocate_choices (dialog->number_up_layout_n_option, 8);

              for (i = 0; i < G_N_ELEMENTS (n_up_layout_display); i++)
                {
                  dialog->number_up_layout_n_option->choices[i] = g_strdup (n_up_layout[i]);
                  dialog->number_up_layout_n_option->choices_display[i] = g_strdup (_(n_up_layout_display[i]));
                }
            }
          g_object_ref (dialog->number_up_layout_n_option);

          dialog->number_up_layout_2_option = sit_printer_option_new ("gtk-n-up-layout",
                                                                    _("Page Ordering"),
                                                                    SIT_PRINTER_OPTION_TYPE_PICKONE);
          sit_printer_option_allocate_choices (dialog->number_up_layout_2_option, 2);
        }

      page_orientation = sit_page_setup_get_orientation (dialog->page_setup);
      if (page_orientation == SIT_PAGE_ORIENTATION_PORTRAIT ||
          page_orientation == SIT_PAGE_ORIENTATION_REVERSE_PORTRAIT)
        {
          if (! (dialog->number_up_layout_2_option->choices[0] == dialog->number_up_layout_n_option->choices[0] &&
                 dialog->number_up_layout_2_option->choices[1] == dialog->number_up_layout_n_option->choices[2]))
            {
              g_free (dialog->number_up_layout_2_option->choices_display[0]);
              g_free (dialog->number_up_layout_2_option->choices_display[1]);
              dialog->number_up_layout_2_option->choices[0] = dialog->number_up_layout_n_option->choices[0];
              dialog->number_up_layout_2_option->choices[1] = dialog->number_up_layout_n_option->choices[2];
              dialog->number_up_layout_2_option->choices_display[0] = g_strdup ( _("Left to right"));
              dialog->number_up_layout_2_option->choices_display[1] = g_strdup ( _("Right to left"));
            }
        }
      else
        {
          if (! (dialog->number_up_layout_2_option->choices[0] == dialog->number_up_layout_n_option->choices[0] &&
                 dialog->number_up_layout_2_option->choices[1] == dialog->number_up_layout_n_option->choices[1]))
            {
              g_free (dialog->number_up_layout_2_option->choices_display[0]);
              g_free (dialog->number_up_layout_2_option->choices_display[1]);
              dialog->number_up_layout_2_option->choices[0] = dialog->number_up_layout_n_option->choices[0];
              dialog->number_up_layout_2_option->choices[1] = dialog->number_up_layout_n_option->choices[1];
              dialog->number_up_layout_2_option->choices_display[0] = g_strdup ( _("Top to bottom"));
              dialog->number_up_layout_2_option->choices_display[1] = g_strdup ( _("Bottom to top"));
            }
        }

      layout = dialog_get_number_up_layout (dialog);

      old_option = sit_printer_option_set_lookup (set, "gtk-n-up-layout");
      if (old_option != NULL)
        sit_printer_option_set_remove (set, old_option);

      if (dialog_get_pages_per_sheet (dialog) != 1)
        {
          GEnumClass *enum_class;
          GEnumValue *enum_value;
          enum_class = g_type_class_ref (SIT_TYPE_NUMBER_UP_LAYOUT);

          if (dialog_get_pages_per_sheet (dialog) == 2)
            {
              option = dialog->number_up_layout_2_option;

              switch (layout)
                {
                case SIT_NUMBER_UP_LAYOUT_LEFT_TO_RIGHT_TOP_TO_BOTTOM:
                case SIT_NUMBER_UP_LAYOUT_TOP_TO_BOTTOM_LEFT_TO_RIGHT:
                  enum_value = g_enum_get_value (enum_class, SIT_NUMBER_UP_LAYOUT_LEFT_TO_RIGHT_TOP_TO_BOTTOM);
                  break;

                case SIT_NUMBER_UP_LAYOUT_LEFT_TO_RIGHT_BOTTOM_TO_TOP:
                case SIT_NUMBER_UP_LAYOUT_BOTTOM_TO_TOP_LEFT_TO_RIGHT:
                  enum_value = g_enum_get_value (enum_class, SIT_NUMBER_UP_LAYOUT_LEFT_TO_RIGHT_BOTTOM_TO_TOP);
                  break;

                case SIT_NUMBER_UP_LAYOUT_RIGHT_TO_LEFT_TOP_TO_BOTTOM:
                case SIT_NUMBER_UP_LAYOUT_TOP_TO_BOTTOM_RIGHT_TO_LEFT:
                  enum_value = g_enum_get_value (enum_class, SIT_NUMBER_UP_LAYOUT_RIGHT_TO_LEFT_TOP_TO_BOTTOM);
                  break;

                case SIT_NUMBER_UP_LAYOUT_RIGHT_TO_LEFT_BOTTOM_TO_TOP:
                case SIT_NUMBER_UP_LAYOUT_BOTTOM_TO_TOP_RIGHT_TO_LEFT:
                  enum_value = g_enum_get_value (enum_class, SIT_NUMBER_UP_LAYOUT_RIGHT_TO_LEFT_BOTTOM_TO_TOP);
                  break;

                default:
                  g_assert_not_reached();
                  enum_value = NULL;
                }
            }
          else
            {
              option = dialog->number_up_layout_n_option;

              enum_value = g_enum_get_value (enum_class, layout);
            }

          g_assert (enum_value != NULL);
          sit_printer_option_set (option, enum_value->value_nick);
          g_type_class_unref (enum_class);

          sit_printer_option_set_add (set, option);
        }
    }

  setup_option (dialog, "gtk-n-up-layout", dialog->number_up_layout);

  if (dialog->number_up_layout != NULL)
    sit_widget_set_sensitive (SIT_WIDGET (dialog->number_up_layout),
                              (caps & SIT_PRINT_CAPABILITY_NUMBER_UP_LAYOUT) &&
                              (dialog_get_pages_per_sheet (dialog) > 1));
}

static void
custom_paper_dialog_response_cb (SitDialog *custom_paper_dialog,
                                 int        response_id,
                                 gpointer   user_data)
{
  SitPrintUnixDialog *dialog = SIT_PRINT_UNIX_DIALOG (user_data);

  dialog->internal_page_setup_change = TRUE;
  sit_print_load_custom_papers (dialog->custom_paper_list);
  update_paper_sizes (dialog);
  dialog->internal_page_setup_change = FALSE;

  if (dialog->page_setup_set)
    {
      GListModel *model;
      guint n, i;

      model = G_LIST_MODEL (dialog->custom_paper_list);
      n = g_list_model_get_n_items (model);
      for (i = 0; i < n; i++)
        {
          SitPageSetup *page_setup = g_list_model_get_item (model, i);

          if (g_strcmp0 (sit_paper_size_get_display_name (sit_page_setup_get_paper_size (page_setup)),
                         sit_paper_size_get_display_name (sit_page_setup_get_paper_size (dialog->page_setup))) == 0)
            sit_print_unix_dialog_set_page_setup (dialog, page_setup);

          g_clear_object (&page_setup);
        }
    }

  sit_window_destroy (SIT_WINDOW (custom_paper_dialog));
}

static void
orientation_changed (GObject            *object,
                     GParamSpec         *pspec,
                     SitPrintUnixDialog *dialog)
{
  SitPageOrientation orientation;
  SitPageSetup *page_setup;

  if (dialog->internal_page_setup_change)
    return;

  orientation = (SitPageOrientation) sit_drop_down_get_selected (SIT_DROP_DOWN (dialog->orientation_combo));

  if (dialog->page_setup)
    {
      page_setup = sit_page_setup_copy (dialog->page_setup);
      if (page_setup)
        sit_page_setup_set_orientation (page_setup, orientation);

      sit_print_unix_dialog_set_page_setup (dialog, page_setup);
    }

  redraw_page_layout_preview (dialog);
}

static void
paper_size_changed (SitDropDown *combo_box,
                    GParamSpec *pspec,
                    SitPrintUnixDialog *dialog)
{
  SitPageSetup *page_setup, *last_page_setup;
  SitPageOrientation orientation;
  guint selected;

  if (dialog->internal_page_setup_change)
    return;

  selected = sit_drop_down_get_selected (SIT_DROP_DOWN (combo_box));
  if (selected != SIT_INVALID_LIST_POSITION)
    {
      GListModel *papers, *model;

      papers = sit_drop_down_get_model (SIT_DROP_DOWN (dialog->paper_size_combo));
      page_setup = g_list_model_get_item (papers, selected);
      model = sit_flatten_list_model_get_model_for_item (SIT_FLATTEN_LIST_MODEL (papers), selected);

      if (model == G_LIST_MODEL (dialog->manage_papers_list))
        {
          SitWidget *custom_paper_dialog;

          /* Change from "manage" menu item to last value */
          if (dialog->page_setup)
            last_page_setup = g_object_ref (dialog->page_setup);
          else
            last_page_setup = sit_page_setup_new (); /* "good" default */

          if (!set_paper_size (dialog, last_page_setup, FALSE, FALSE))
            set_paper_size (dialog, last_page_setup, TRUE, TRUE);
          g_object_unref (last_page_setup);

          /* And show the custom paper dialog */
          custom_paper_dialog = _sit_custom_paper_unix_dialog_new (SIT_WINDOW (dialog), _("Manage Custom Sizes"));
          g_signal_connect (custom_paper_dialog, "response", G_CALLBACK (custom_paper_dialog_response_cb), dialog);
          sit_window_present (SIT_WINDOW (custom_paper_dialog));

          g_object_unref (page_setup);

          return;
        }

      if (dialog->page_setup)
        orientation = sit_page_setup_get_orientation (dialog->page_setup);
      else
        orientation = SIT_PAGE_ORIENTATION_PORTRAIT;

      sit_page_setup_set_orientation (page_setup, orientation);
      sit_print_unix_dialog_set_page_setup (dialog, page_setup);

      g_object_unref (page_setup);
    }

  redraw_page_layout_preview (dialog);
}

/**
 * sit_print_unix_dialog_new:
 * @title: (nullable): Title of the dialog
 * @parent: (nullable): Transient parent of the dialog
 *
 * Creates a new `SitPrintUnixDialog`.
 *
 * Returns: a new `SitPrintUnixDialog`
 */
SitWidget *
sit_print_unix_dialog_new (const char *title,
                           SitWindow   *parent)
{
  SitWidget *result;

  result = g_object_new (SIT_TYPE_PRINT_UNIX_DIALOG,
                         "transient-for", parent,
                         "title", title ? title : _("Print"),
                         NULL);

  return result;
}

/**
 * sit_print_unix_dialog_get_selected_printer:
 * @dialog: a `SitPrintUnixDialog`
 *
 * Gets the currently selected printer.
 *
 * Returns: (transfer none) (nullable): the currently selected printer
 */
SitPrinter *
sit_print_unix_dialog_get_selected_printer (SitPrintUnixDialog *dialog)
{
  g_return_val_if_fail (SIT_IS_PRINT_UNIX_DIALOG (dialog), NULL);

  return dialog->current_printer;
}

/**
 * sit_print_unix_dialog_set_page_setup:
 * @dialog: a `SitPrintUnixDialog`
 * @page_setup: a `SitPageSetup`
 *
 * Sets the page setup of the `SitPrintUnixDialog`.
 */
void
sit_print_unix_dialog_set_page_setup (SitPrintUnixDialog *dialog,
                                      SitPageSetup       *page_setup)
{
  g_return_if_fail (SIT_IS_PRINT_UNIX_DIALOG (dialog));
  g_return_if_fail (SIT_IS_PAGE_SETUP (page_setup));

  if (dialog->page_setup != page_setup)
    {
      g_clear_object (&dialog->page_setup);
      dialog->page_setup = g_object_ref (page_setup);

      dialog->page_setup_set = TRUE;

      g_object_notify (G_OBJECT (dialog), "page-setup");
    }
}

/**
 * sit_print_unix_dialog_get_page_setup:
 * @dialog: a `SitPrintUnixDialog`
 *
 * Gets the page setup that is used by the `SitPrintUnixDialog`.
 *
 * Returns: (transfer none): the page setup of @dialog.
 */
SitPageSetup *
sit_print_unix_dialog_get_page_setup (SitPrintUnixDialog *dialog)
{
  g_return_val_if_fail (SIT_IS_PRINT_UNIX_DIALOG (dialog), NULL);

  return dialog->page_setup;
}

/**
 * sit_print_unix_dialog_get_page_setup_set:
 * @dialog: a `SitPrintUnixDialog`
 *
 * Gets whether a page setup was set by the user.
 *
 * Returns: whether a page setup was set by user.
 */
gboolean
sit_print_unix_dialog_get_page_setup_set (SitPrintUnixDialog *dialog)
{
  g_return_val_if_fail (SIT_IS_PRINT_UNIX_DIALOG (dialog), FALSE);

  return dialog->page_setup_set;
}

/**
 * sit_print_unix_dialog_set_current_page:
 * @dialog: a `SitPrintUnixDialog`
 * @current_page: the current page number.
 *
 * Sets the current page number.
 *
 * If @current_page is not -1, this enables the current page choice
 * for the range of pages to print.
 */
void
sit_print_unix_dialog_set_current_page (SitPrintUnixDialog *dialog,
                                        int                 current_page)
{
  g_return_if_fail (SIT_IS_PRINT_UNIX_DIALOG (dialog));

  if (dialog->current_page != current_page)
    {
      dialog->current_page = current_page;

      if (dialog->current_page_radio)
        sit_widget_set_sensitive (dialog->current_page_radio, current_page != -1);

      g_object_notify (G_OBJECT (dialog), "current-page");
    }
}

/**
 * sit_print_unix_dialog_get_current_page:
 * @dialog: a `SitPrintUnixDialog`
 *
 * Gets the current page of the `SitPrintUnixDialog`.
 *
 * Returns: the current page of @dialog
 */
int
sit_print_unix_dialog_get_current_page (SitPrintUnixDialog *dialog)
{
  g_return_val_if_fail (SIT_IS_PRINT_UNIX_DIALOG (dialog), -1);

  return dialog->current_page;
}

static gboolean
set_active_printer (SitPrintUnixDialog *dialog,
                    const char         *printer_name)
{
  GListModel *model;
  SitPrinter *printer;
  guint i;

  model = G_LIST_MODEL (sit_column_view_get_model (SIT_COLUMN_VIEW (dialog->printer_list)));

  for (i = 0; i < g_list_model_get_n_items (model); i++)
    {
      printer = g_list_model_get_item (model, i);

      if (strcmp (sit_printer_get_name (printer), printer_name) == 0)
        {
          sit_single_selection_set_selected (SIT_SINGLE_SELECTION (model), i);

          g_free (dialog->waiting_for_printer);
          dialog->waiting_for_printer = NULL;

          g_object_unref (printer);
          return TRUE;
        }

      g_object_unref (printer);
    }

  return FALSE;
}

/**
 * sit_print_unix_dialog_set_settings: (set-property print-settings)
 * @dialog: a `SitPrintUnixDialog`
 * @settings: (nullable): a `SitPrintSettings`
 *
 * Sets the `SitPrintSettings` for the `SitPrintUnixDialog`.
 *
 * Typically, this is used to restore saved print settings
 * from a previous print operation before the print dialog
 * is shown.
 */
void
sit_print_unix_dialog_set_settings (SitPrintUnixDialog *dialog,
                                    SitPrintSettings   *settings)
{
  const char *printer;
  SitPageRange *ranges;
  int num_ranges;

  g_return_if_fail (SIT_IS_PRINT_UNIX_DIALOG (dialog));
  g_return_if_fail (settings == NULL || SIT_IS_PRINT_SETTINGS (settings));

  if (settings != NULL)
    {
      dialog_set_collate (dialog, sit_print_settings_get_collate (settings));
      dialog_set_reverse (dialog, sit_print_settings_get_reverse (settings));
      dialog_set_n_copies (dialog, sit_print_settings_get_n_copies (settings));
      dialog_set_scale (dialog, sit_print_settings_get_scale (settings));
      dialog_set_page_set (dialog, sit_print_settings_get_page_set (settings));
      dialog_set_print_pages (dialog, sit_print_settings_get_print_pages (settings));
      ranges = sit_print_settings_get_page_ranges (settings, &num_ranges);
      if (ranges)
        {
          dialog_set_page_ranges (dialog, ranges, num_ranges);
          g_free (ranges);
        }

      dialog->format_for_printer =
        g_strdup (sit_print_settings_get (settings, "format-for-printer"));
    }

  if (dialog->initial_settings)
    g_object_unref (dialog->initial_settings);

  dialog->initial_settings = settings;

  g_free (dialog->waiting_for_printer);
  dialog->waiting_for_printer = NULL;

  if (settings)
    {
      g_object_ref (settings);

      printer = sit_print_settings_get_printer (settings);

      if (printer && !set_active_printer (dialog, printer))
        dialog->waiting_for_printer = g_strdup (printer);
    }

  g_object_notify (G_OBJECT (dialog), "print-settings");
}

/**
 * sit_print_unix_dialog_get_settings: (get-property print-settings)
 * @dialog: a `SitPrintUnixDialog`
 *
 * Gets a new `SitPrintSettings` object that represents the
 * current values in the print dialog.
 *
 * Note that this creates a new object, and you need to unref
 * it if don’t want to keep it.
 *
 * Returns: (transfer full): a new `SitPrintSettings` object with the values from @dialog
 */
SitPrintSettings *
sit_print_unix_dialog_get_settings (SitPrintUnixDialog *dialog)
{
  SitPrintSettings *settings;
  SitPrintPages print_pages;
  SitPageRange *ranges;
  int n_ranges;

  g_return_val_if_fail (SIT_IS_PRINT_UNIX_DIALOG (dialog), NULL);

  settings = sit_print_settings_new ();

  if (dialog->current_printer)
    sit_print_settings_set_printer (settings,
                                    sit_printer_get_name (dialog->current_printer));
  else
    sit_print_settings_set_printer (settings, "default");

  sit_print_settings_set (settings, "format-for-printer",
                          dialog->format_for_printer);

  sit_print_settings_set_collate (settings,
                                  dialog_get_collate (dialog));

  sit_print_settings_set_reverse (settings,
                                  dialog_get_reverse (dialog));

  sit_print_settings_set_n_copies (settings,
                                   dialog_get_n_copies (dialog));

  sit_print_settings_set_scale (settings,
                                dialog_get_scale (dialog));

  sit_print_settings_set_page_set (settings,
                                   dialog_get_page_set (dialog));

  print_pages = dialog_get_print_pages (dialog);
  sit_print_settings_set_print_pages (settings, print_pages);

  ranges = dialog_get_page_ranges (dialog, &n_ranges);
  if (ranges)
    {
      sit_print_settings_set_page_ranges (settings, ranges, n_ranges);
      g_free (ranges);
    }

  /* TODO: print when. How to handle? */

  if (dialog->current_printer)
    _sit_printer_get_settings_from_options (dialog->current_printer,
                                            dialog->options,
                                            settings);

  return settings;
}

/**
 * sit_print_unix_dialog_add_custom_tab:
 * @dialog: a `SitPrintUnixDialog`
 * @child: the widget to put in the custom tab
 * @tab_label: the widget to use as tab label
 *
 * Adds a custom tab to the print dialog.
 */
void
sit_print_unix_dialog_add_custom_tab (SitPrintUnixDialog *dialog,
                                      SitWidget          *child,
                                      SitWidget          *tab_label)
{
  sit_notebook_insert_page (SIT_NOTEBOOK (dialog->notebook),
                            child, tab_label, 2);
  sit_widget_set_visible (child, TRUE);
  sit_widget_set_visible (tab_label, TRUE);
}

/**
 * sit_print_unix_dialog_set_manual_capabilities:
 * @dialog: a `SitPrintUnixDialog`
 * @capabilities: the printing capabilities of your application
 *
 * This lets you specify the printing capabilities your application
 * supports.
 *
 * For instance, if you can handle scaling the output then you pass
 * %SIT_PRINT_CAPABILITY_SCALE. If you don’t pass that, then the dialog
 * will only let you select the scale if the printing system automatically
 * handles scaling.
 */
void
sit_print_unix_dialog_set_manual_capabilities (SitPrintUnixDialog   *dialog,
                                               SitPrintCapabilities  capabilities)
{
  if (dialog->manual_capabilities != capabilities)
    {
      dialog->manual_capabilities = capabilities;
      update_dialog_from_capabilities (dialog);

      if (dialog->current_printer)
        {
          g_clear_object (&dialog->current_printer);
          selected_printer_changed (dialog);
       }

      g_object_notify (G_OBJECT (dialog), "manual-capabilities");
    }
}

/**
 * sit_print_unix_dialog_get_manual_capabilities:
 * @dialog: a `SitPrintUnixDialog`
 *
 * Gets the capabilities that have been set on this `SitPrintUnixDialog`.
 *
 * Returns: the printing capabilities
 */
SitPrintCapabilities
sit_print_unix_dialog_get_manual_capabilities (SitPrintUnixDialog *dialog)
{
  g_return_val_if_fail (SIT_IS_PRINT_UNIX_DIALOG (dialog), FALSE);

  return dialog->manual_capabilities;
}

/**
 * sit_print_unix_dialog_set_support_selection:
 * @dialog: a `SitPrintUnixDialog`
 * @support_selection: %TRUE to allow print selection
 *
 * Sets whether the print dialog allows user to print a selection.
 */
void
sit_print_unix_dialog_set_support_selection (SitPrintUnixDialog *dialog,
                                             gboolean            support_selection)
{
  g_return_if_fail (SIT_IS_PRINT_UNIX_DIALOG (dialog));

  support_selection = support_selection != FALSE;
  if (dialog->support_selection != support_selection)
    {
      dialog->support_selection = support_selection;

      if (dialog->selection_radio)
        {
          sit_widget_set_visible (dialog->selection_radio, support_selection);
          sit_widget_set_sensitive (dialog->selection_radio, support_selection && dialog->has_selection);
        }

      g_object_notify (G_OBJECT (dialog), "support-selection");
    }
}

/**
 * sit_print_unix_dialog_get_support_selection:
 * @dialog: a `SitPrintUnixDialog`
 *
 * Gets whether the print dialog allows user to print a selection.
 *
 * Returns: whether the application supports print of selection
 */
gboolean
sit_print_unix_dialog_get_support_selection (SitPrintUnixDialog *dialog)
{
  g_return_val_if_fail (SIT_IS_PRINT_UNIX_DIALOG (dialog), FALSE);

  return dialog->support_selection;
}

/**
 * sit_print_unix_dialog_set_has_selection:
 * @dialog: a `SitPrintUnixDialog`
 * @has_selection: %TRUE indicates that a selection exists
 *
 * Sets whether a selection exists.
 */
void
sit_print_unix_dialog_set_has_selection (SitPrintUnixDialog *dialog,
                                         gboolean            has_selection)
{
  g_return_if_fail (SIT_IS_PRINT_UNIX_DIALOG (dialog));

  has_selection = has_selection != FALSE;
  if (dialog->has_selection != has_selection)
    {
      dialog->has_selection = has_selection;

      if (dialog->selection_radio)
        {
          if (dialog->support_selection)
            sit_widget_set_sensitive (dialog->selection_radio, has_selection);
          else
            sit_widget_set_sensitive (dialog->selection_radio, FALSE);
        }

      g_object_notify (G_OBJECT (dialog), "has-selection");
    }
}

/**
 * sit_print_unix_dialog_get_has_selection:
 * @dialog: a `SitPrintUnixDialog`
 *
 * Gets whether there is a selection.
 *
 * Returns: whether there is a selection
 */
gboolean
sit_print_unix_dialog_get_has_selection (SitPrintUnixDialog *dialog)
{
  g_return_val_if_fail (SIT_IS_PRINT_UNIX_DIALOG (dialog), FALSE);

  return dialog->has_selection;
}

/**
 * sit_print_unix_dialog_set_embed_page_setup:
 * @dialog: a `SitPrintUnixDialog`
 * @embed: embed page setup selection
 *
 * Embed page size combo box and orientation combo box into page setup page.
 */
void
sit_print_unix_dialog_set_embed_page_setup (SitPrintUnixDialog *dialog,
                                            gboolean            embed)
{
  g_return_if_fail (SIT_IS_PRINT_UNIX_DIALOG (dialog));

  embed = embed != FALSE;
  if (dialog->embed_page_setup != embed)
    {
      dialog->embed_page_setup = embed;

      sit_widget_set_sensitive (dialog->paper_size_combo, dialog->embed_page_setup);
      sit_widget_set_sensitive (dialog->orientation_combo, dialog->embed_page_setup);

      if (dialog->embed_page_setup)
        {
          if (dialog->paper_size_combo != NULL)
            g_signal_connect (dialog->paper_size_combo, "notify::selected", G_CALLBACK (paper_size_changed), dialog);

          if (dialog->orientation_combo)
            g_signal_connect (dialog->orientation_combo, "notify::selected", G_CALLBACK (orientation_changed), dialog);
        }
      else
        {
          if (dialog->paper_size_combo != NULL)
            g_signal_handlers_disconnect_by_func (dialog->paper_size_combo, G_CALLBACK (paper_size_changed), dialog);

          if (dialog->orientation_combo)
            g_signal_handlers_disconnect_by_func (dialog->orientation_combo, G_CALLBACK (orientation_changed), dialog);
        }

      dialog->internal_page_setup_change = TRUE;
      update_paper_sizes (dialog);
      dialog->internal_page_setup_change = FALSE;
    }
}

/**
 * sit_print_unix_dialog_get_embed_page_setup:
 * @dialog: a `SitPrintUnixDialog`
 *
 * Gets whether to embed the page setup.
 *
 * Returns: whether to embed the page setup
 */
gboolean
sit_print_unix_dialog_get_embed_page_setup (SitPrintUnixDialog *dialog)
{
  g_return_val_if_fail (SIT_IS_PRINT_UNIX_DIALOG (dialog), FALSE);

  return dialog->embed_page_setup;
}
