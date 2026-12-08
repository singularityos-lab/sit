/* GTK - The GIMP Toolkit
 * sitprintoperation.h: Print Operation
 * Copyright (C) 2006, Red Hat, Inc.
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

#pragma once


#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <cairo.h>
#include <sit/sit.h>

#include <sit/print/sitpagesetup.h>
#include <sit/print/sitprintsettings.h>
#include <sit/print/sitprintcontext.h>
#include <sit/print/sitprintoperationpreview.h>


G_BEGIN_DECLS

#define SIT_TYPE_PRINT_OPERATION                (sit_print_operation_get_type ())
#define SIT_PRINT_OPERATION(obj)                (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_PRINT_OPERATION, SitPrintOperation))
#define SIT_PRINT_OPERATION_CLASS(klass)        (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_PRINT_OPERATION, SitPrintOperationClass))
#define SIT_IS_PRINT_OPERATION(obj)             (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_PRINT_OPERATION))
#define SIT_IS_PRINT_OPERATION_CLASS(klass)     (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_PRINT_OPERATION))
#define SIT_PRINT_OPERATION_GET_CLASS(obj)      (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_PRINT_OPERATION, SitPrintOperationClass))

typedef struct _SitPrintOperationClass   SitPrintOperationClass;
typedef struct _SitPrintOperationPrivate SitPrintOperationPrivate;
typedef struct _SitPrintOperation        SitPrintOperation;

/**
 * SitPrintStatus:
 * @SIT_PRINT_STATUS_INITIAL: The printing has not started yet; this
 *   status is set initially, and while the print dialog is shown.
 * @SIT_PRINT_STATUS_PREPARING: This status is set while the begin-print
 *   signal is emitted and during pagination.
 * @SIT_PRINT_STATUS_GENERATING_DATA: This status is set while the
 *   pages are being rendered.
 * @SIT_PRINT_STATUS_SENDING_DATA: The print job is being sent off to the
 *   printer.
 * @SIT_PRINT_STATUS_PENDING: The print job has been sent to the printer,
 *   but is not printed for some reason, e.g. the printer may be stopped.
 * @SIT_PRINT_STATUS_PENDING_ISSUE: Some problem has occurred during
 *   printing, e.g. a paper jam.
 * @SIT_PRINT_STATUS_PRINTING: The printer is processing the print job.
 * @SIT_PRINT_STATUS_FINISHED: The printing has been completed successfully.
 * @SIT_PRINT_STATUS_FINISHED_ABORTED: The printing has been aborted.
 *
 * The status gives a rough indication of the completion of a running
 * print operation.
 */
typedef enum {
  SIT_PRINT_STATUS_INITIAL,
  SIT_PRINT_STATUS_PREPARING,
  SIT_PRINT_STATUS_GENERATING_DATA,
  SIT_PRINT_STATUS_SENDING_DATA,
  SIT_PRINT_STATUS_PENDING,
  SIT_PRINT_STATUS_PENDING_ISSUE,
  SIT_PRINT_STATUS_PRINTING,
  SIT_PRINT_STATUS_FINISHED,
  SIT_PRINT_STATUS_FINISHED_ABORTED
} SitPrintStatus;

/**
 * SitPrintOperationResult:
 * @SIT_PRINT_OPERATION_RESULT_ERROR: An error has occurred.
 * @SIT_PRINT_OPERATION_RESULT_APPLY: The print settings should be stored.
 * @SIT_PRINT_OPERATION_RESULT_CANCEL: The print operation has been canceled,
 *   the print settings should not be stored.
 * @SIT_PRINT_OPERATION_RESULT_IN_PROGRESS: The print operation is not complete
 *   yet. This value will only be returned when running asynchronously.
 *
 * The result of a print operation.
 *
 * A value of this type is returned by [method@Sit.PrintOperation.run].
 */
typedef enum {
  SIT_PRINT_OPERATION_RESULT_ERROR,
  SIT_PRINT_OPERATION_RESULT_APPLY,
  SIT_PRINT_OPERATION_RESULT_CANCEL,
  SIT_PRINT_OPERATION_RESULT_IN_PROGRESS
} SitPrintOperationResult;

/**
 * SitPrintOperationAction:
 * @SIT_PRINT_OPERATION_ACTION_PRINT_DIALOG: Show the print dialog.
 * @SIT_PRINT_OPERATION_ACTION_PRINT: Start to print without showing
 *   the print dialog, based on the current print settings, if possible.
 *   Depending on the platform, a print dialog might appear anyway.
 * @SIT_PRINT_OPERATION_ACTION_PREVIEW: Show the print preview.
 * @SIT_PRINT_OPERATION_ACTION_EXPORT: Export to a file. This requires
 *   the export-filename property to be set.
 *
 * Determines what action the print operation should perform.
 *
 * A parameter of this typs is passed to [method@Sit.PrintOperation.run].
 */
typedef enum {
  SIT_PRINT_OPERATION_ACTION_PRINT_DIALOG,
  SIT_PRINT_OPERATION_ACTION_PRINT,
  SIT_PRINT_OPERATION_ACTION_PREVIEW,
  SIT_PRINT_OPERATION_ACTION_EXPORT
} SitPrintOperationAction;


struct _SitPrintOperation
{
  GObject parent_instance;

  /*< private >*/
  SitPrintOperationPrivate *priv;
};

/**
 * SitPrintOperationClass:
 * @parent_class: The parent class.
 * @done: Signal emitted when the print operation run has finished
 *    doing everything required for printing.
 * @begin_print: Signal emitted after the user has finished changing
 *    print settings in the dialog, before the actual rendering starts.
 * @paginate: Signal emitted after the “begin-print” signal, but
 *    before the actual rendering starts.
 * @request_page_setup: Emitted once for every page that is printed,
 *    to give the application a chance to modify the page setup.
 * @draw_page: Signal emitted for every page that is printed.
 * @end_print: Signal emitted after all pages have been rendered.
 * @status_changed: Emitted at between the various phases of the print
 *    operation.
 * @create_custom_widget: Signal emitted when displaying the print dialog.
 * @custom_widget_apply: Signal emitted right before “begin-print” if
 *    you added a custom widget in the “create-custom-widget” handler.
 * @preview: Signal emitted when a preview is requested from the
 *    native dialog.
 * @update_custom_widget: Emitted after change of selected printer.
 */
struct _SitPrintOperationClass
{
  GObjectClass parent_class;

  /*< public >*/

  void     (*done)               (SitPrintOperation *operation,
                                  SitPrintOperationResult result);
  void     (*begin_print)        (SitPrintOperation *operation,
                                  SitPrintContext   *context);
  gboolean (*paginate)           (SitPrintOperation *operation,
                                  SitPrintContext   *context);
  void     (*request_page_setup) (SitPrintOperation *operation,
                                  SitPrintContext   *context,
                                  int                page_nr,
                                  SitPageSetup      *setup);
  void     (*draw_page)          (SitPrintOperation *operation,
                                  SitPrintContext   *context,
                                  int                page_nr);
  void     (*end_print)          (SitPrintOperation *operation,
                                  SitPrintContext   *context);
  void     (*status_changed)     (SitPrintOperation *operation);

  SitWidget *(*create_custom_widget) (SitPrintOperation *operation);
  void       (*custom_widget_apply)  (SitPrintOperation *operation,
                                      SitWidget         *widget);

  gboolean (*preview)        (SitPrintOperation        *operation,
                              SitPrintOperationPreview *preview,
                              SitPrintContext          *context,
                              SitWindow                *parent);

  void     (*update_custom_widget) (SitPrintOperation *operation,
                                    SitWidget         *widget,
                                    SitPageSetup      *setup,
                                    SitPrintSettings  *settings);

  /*< private >*/

  gpointer padding[8];
};

/**
 * SIT_PRINT_ERROR:
 *
 * The error domain for `SitPrintError` errors.
 */
#define SIT_PRINT_ERROR sit_print_error_quark ()

/**
 * SitPrintError:
 * @SIT_PRINT_ERROR_GENERAL: An unspecified error occurred.
 * @SIT_PRINT_ERROR_INTERNAL_ERROR: An internal error occurred.
 * @SIT_PRINT_ERROR_NOMEM: A memory allocation failed.
 * @SIT_PRINT_ERROR_INVALID_FILE: An error occurred while loading a page setup
 *   or paper size from a key file.
 *
 * Error codes that identify various errors that can occur while
 * using the GTK printing support.
 */
typedef enum
{
  SIT_PRINT_ERROR_GENERAL,
  SIT_PRINT_ERROR_INTERNAL_ERROR,
  SIT_PRINT_ERROR_NOMEM,
  SIT_PRINT_ERROR_INVALID_FILE
} SitPrintError;

GDK_AVAILABLE_IN_ALL
GQuark sit_print_error_quark (void);

GDK_AVAILABLE_IN_ALL
GType                   sit_print_operation_get_type               (void) G_GNUC_CONST;
GDK_AVAILABLE_IN_ALL
SitPrintOperation *     sit_print_operation_new                    (void);
GDK_AVAILABLE_IN_ALL
void                    sit_print_operation_set_default_page_setup (SitPrintOperation  *op,
                                                                    SitPageSetup       *default_page_setup);
GDK_AVAILABLE_IN_ALL
SitPageSetup *          sit_print_operation_get_default_page_setup (SitPrintOperation  *op);
GDK_AVAILABLE_IN_ALL
void                    sit_print_operation_set_print_settings     (SitPrintOperation  *op,
                                                                    SitPrintSettings   *print_settings);
GDK_AVAILABLE_IN_ALL
SitPrintSettings *      sit_print_operation_get_print_settings     (SitPrintOperation  *op);
GDK_AVAILABLE_IN_ALL
void                    sit_print_operation_set_job_name           (SitPrintOperation  *op,
                                                                    const char         *job_name);
GDK_AVAILABLE_IN_ALL
void                    sit_print_operation_set_n_pages            (SitPrintOperation  *op,
                                                                    int                 n_pages);
GDK_AVAILABLE_IN_ALL
void                    sit_print_operation_set_current_page       (SitPrintOperation  *op,
                                                                    int                 current_page);
GDK_AVAILABLE_IN_ALL
void                    sit_print_operation_set_use_full_page      (SitPrintOperation  *op,
                                                                    gboolean            full_page);
GDK_AVAILABLE_IN_ALL
void                    sit_print_operation_set_unit               (SitPrintOperation  *op,
                                                                    SitUnit             unit);
GDK_AVAILABLE_IN_ALL
void                    sit_print_operation_set_export_filename    (SitPrintOperation  *op,
                                                                    const char         *filename);
GDK_AVAILABLE_IN_ALL
void                    sit_print_operation_set_track_print_status (SitPrintOperation  *op,
                                                                    gboolean            track_status);
GDK_AVAILABLE_IN_ALL
void                    sit_print_operation_set_show_progress      (SitPrintOperation  *op,
                                                                    gboolean            show_progress);
GDK_AVAILABLE_IN_ALL
void                    sit_print_operation_set_allow_async        (SitPrintOperation  *op,
                                                                    gboolean            allow_async);
GDK_AVAILABLE_IN_ALL
void                    sit_print_operation_set_custom_tab_label   (SitPrintOperation  *op,
                                                                    const char         *label);
GDK_AVAILABLE_IN_ALL
SitPrintOperationResult sit_print_operation_run                    (SitPrintOperation  *op,
                                                                    SitPrintOperationAction action,
                                                                    SitWindow          *parent,
                                                                    GError            **error);
GDK_AVAILABLE_IN_ALL
void                    sit_print_operation_get_error              (SitPrintOperation  *op,
                                                                    GError            **error);
GDK_AVAILABLE_IN_ALL
SitPrintStatus          sit_print_operation_get_status             (SitPrintOperation  *op);
GDK_AVAILABLE_IN_ALL
const char *           sit_print_operation_get_status_string      (SitPrintOperation  *op);
GDK_AVAILABLE_IN_ALL
gboolean                sit_print_operation_is_finished            (SitPrintOperation  *op);
GDK_AVAILABLE_IN_ALL
void                    sit_print_operation_cancel                 (SitPrintOperation  *op);
GDK_AVAILABLE_IN_ALL
void                    sit_print_operation_draw_page_finish       (SitPrintOperation  *op);
GDK_AVAILABLE_IN_ALL
void                    sit_print_operation_set_defer_drawing      (SitPrintOperation  *op);
GDK_AVAILABLE_IN_ALL
void                    sit_print_operation_set_support_selection  (SitPrintOperation  *op,
                                                                    gboolean            support_selection);
GDK_AVAILABLE_IN_ALL
gboolean                sit_print_operation_get_support_selection  (SitPrintOperation  *op);
GDK_AVAILABLE_IN_ALL
void                    sit_print_operation_set_has_selection      (SitPrintOperation  *op,
                                                                    gboolean            has_selection);
GDK_AVAILABLE_IN_ALL
gboolean                sit_print_operation_get_has_selection      (SitPrintOperation  *op);
GDK_AVAILABLE_IN_ALL
void                    sit_print_operation_set_embed_page_setup   (SitPrintOperation  *op,
                                                                    gboolean            embed);
GDK_AVAILABLE_IN_ALL
gboolean                sit_print_operation_get_embed_page_setup   (SitPrintOperation  *op);
GDK_AVAILABLE_IN_ALL
int                     sit_print_operation_get_n_pages_to_print   (SitPrintOperation  *op);

GDK_AVAILABLE_IN_ALL
SitPageSetup           *sit_print_run_page_setup_dialog            (SitWindow          *parent,
                                                                    SitPageSetup       *page_setup,
                                                                    SitPrintSettings   *settings);

/**
 * SitPageSetupDoneFunc:
 * @page_setup: the `SitPageSetup` that has been passed to
 *   sit_print_run_page_setup_dialog_async()
 * @data: (closure): user data that has been passed to
 *   sit_print_run_page_setup_dialog_async()
 *
 * The type of function that is passed to
 * sit_print_run_page_setup_dialog_async().
 *
 * This function will be called when the page setup dialog
 * is dismissed, and also serves as destroy notify for @data.
 */
typedef void  (* SitPageSetupDoneFunc) (SitPageSetup *page_setup,
                                        gpointer      data);

GDK_AVAILABLE_IN_ALL
void                    sit_print_run_page_setup_dialog_async      (SitWindow            *parent,
                                                                    SitPageSetup         *page_setup,
                                                                    SitPrintSettings     *settings,
                                                                    SitPageSetupDoneFunc  done_cb,
                                                                    gpointer              data);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitPrintOperation, g_object_unref)

G_END_DECLS

