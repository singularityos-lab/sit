/* GTK - The GIMP Toolkit
 * sitprintbackend.h: Abstract printer backend interfaces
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

/* This is a "semi-private" header; it is meant only for
 * alternate SitPrintDialog backend modules; no stability guarantees
 * are made at this point
 */
#ifndef SIT_PRINT_BACKEND_ENABLE_UNSUPPORTED
#error "SitPrintBackend is not supported API for general use"
#endif

#include <sit/sit.h>
#include "situnixprint.h"
#include "sitprinteroptionsetprivate.h"

G_BEGIN_DECLS

typedef struct _SitPrintBackendClass    SitPrintBackendClass;
typedef struct _SitPrintBackendPrivate  SitPrintBackendPrivate;

#define SIT_PRINT_BACKEND_ERROR (sit_print_backend_error_quark ())

typedef enum
{
  /* TODO: add specific errors */
  SIT_PRINT_BACKEND_ERROR_GENERIC
} SitPrintBackendError;

SIT_AVAILABLE_IN_ALL
GQuark     sit_print_backend_error_quark      (void);

#define SIT_TYPE_PRINT_BACKEND                  (sit_print_backend_get_type ())
#define SIT_PRINT_BACKEND(obj)                  (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_PRINT_BACKEND, SitPrintBackend))
#define SIT_PRINT_BACKEND_CLASS(klass)          (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_PRINT_BACKEND, SitPrintBackendClass))
#define SIT_IS_PRINT_BACKEND(obj)               (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_PRINT_BACKEND))
#define SIT_IS_PRINT_BACKEND_CLASS(klass)       (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_PRINT_BACKEND))
#define SIT_PRINT_BACKEND_GET_CLASS(obj)        (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_PRINT_BACKEND, SitPrintBackendClass))

typedef enum 
{
  SIT_PRINT_BACKEND_STATUS_UNKNOWN,
  SIT_PRINT_BACKEND_STATUS_OK,
  SIT_PRINT_BACKEND_STATUS_UNAVAILABLE
} SitPrintBackendStatus;

struct _SitPrintBackend
{
  GObject parent_instance;

  SitPrintBackendPrivate *priv;
};

struct _SitPrintBackendClass
{
  GObjectClass parent_class;

  /* Global backend methods: */
  void                   (*request_printer_list)            (SitPrintBackend        *backend);
  void                   (*print_stream)                    (SitPrintBackend        *backend,
							     SitPrintJob            *job,
							     GIOChannel             *data_io,
							     SitPrintJobCompleteFunc callback,
							     gpointer                user_data,
							     GDestroyNotify          dnotify);

  /* Printer methods: */
  void                  (*printer_request_details)           (SitPrinter          *printer);
  cairo_surface_t *     (*printer_create_cairo_surface)      (SitPrinter          *printer,
							      SitPrintSettings    *settings,
							      double               height,
							      double               width,
							      GIOChannel          *cache_io);
  SitPrinterOptionSet * (*printer_get_options)               (SitPrinter          *printer,
							      SitPrintSettings    *settings,
							      SitPageSetup        *page_setup,
							      SitPrintCapabilities capabilities);
  gboolean              (*printer_mark_conflicts)            (SitPrinter          *printer,
							      SitPrinterOptionSet *options);
  void                  (*printer_get_settings_from_options) (SitPrinter          *printer,
							      SitPrinterOptionSet *options,
							      SitPrintSettings    *settings);
  void                  (*printer_prepare_for_print)         (SitPrinter          *printer,
							      SitPrintJob         *print_job,
							      SitPrintSettings    *settings,
							      SitPageSetup        *page_setup);
  GList  *              (*printer_list_papers)               (SitPrinter          *printer);
  SitPageSetup *        (*printer_get_default_page_size)     (SitPrinter          *printer);
  gboolean              (*printer_get_hard_margins)          (SitPrinter          *printer,
							      double              *top,
							      double              *bottom,
							      double              *left,
							      double              *right);
  SitPrintCapabilities  (*printer_get_capabilities)          (SitPrinter          *printer);

  /* Signals */
  void                  (*printer_list_changed)              (SitPrintBackend     *backend);
  void                  (*printer_list_done)                 (SitPrintBackend     *backend);
  void                  (*printer_added)                     (SitPrintBackend     *backend,
							      SitPrinter          *printer);
  void                  (*printer_removed)                   (SitPrintBackend     *backend,
							      SitPrinter          *printer);
  void                  (*printer_status_changed)            (SitPrintBackend     *backend,
							      SitPrinter          *printer);
  void                  (*request_password)                  (SitPrintBackend     *backend,
                                                              gpointer             auth_info_required,
                                                              gpointer             auth_info_default,
                                                              gpointer             auth_info_display,
                                                              gpointer             auth_info_visible,
                                                              const char          *prompt,
                                                              gboolean             can_store_auth_info);

  /* not a signal */
  void                  (*set_password)                      (SitPrintBackend     *backend,
                                                              char               **auth_info_required,
                                                              char               **auth_info,
                                                              gboolean             store_auth_info);

  gboolean              (*printer_get_hard_margins_for_paper_size) (SitPrinter    *printer,
								    SitPaperSize  *paper_size,
								    double        *top,
								    double        *bottom,
								    double        *left,
								    double        *right);
};

#define SIT_PRINT_BACKEND_EXTENSION_POINT_NAME "sit-print-backend"

SIT_AVAILABLE_IN_ALL
GType   sit_print_backend_get_type       (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
GList      *sit_print_backend_get_printer_list     (SitPrintBackend         *print_backend);
SIT_AVAILABLE_IN_ALL
GListModel *sit_print_backend_get_printers         (SitPrintBackend         *print_backend);
SIT_AVAILABLE_IN_ALL
gboolean    sit_print_backend_printer_list_is_done (SitPrintBackend         *print_backend);
SIT_AVAILABLE_IN_ALL
SitPrinter *sit_print_backend_find_printer         (SitPrintBackend         *print_backend,
						    const char              *printer_name);
SIT_AVAILABLE_IN_ALL
void        sit_print_backend_print_stream         (SitPrintBackend         *print_backend,
						    SitPrintJob             *job,
						    GIOChannel              *data_io,
						    SitPrintJobCompleteFunc  callback,
						    gpointer                 user_data,
						    GDestroyNotify           dnotify);
SIT_AVAILABLE_IN_ALL
GList *     sit_print_backend_load_modules         (void);
SIT_AVAILABLE_IN_ALL
void        sit_print_backend_destroy              (SitPrintBackend         *print_backend);
SIT_AVAILABLE_IN_ALL
void        sit_print_backend_set_password         (SitPrintBackend         *backend, 
                                                    char                   **auth_info_required,
                                                    char                   **auth_info,
                                                    gboolean                 can_store_auth_info);

/* Backend-only functions for SitPrintBackend */

SIT_AVAILABLE_IN_ALL
void        sit_print_backend_add_printer          (SitPrintBackend         *print_backend,
						    SitPrinter              *printer);
SIT_AVAILABLE_IN_ALL
void        sit_print_backend_remove_printer       (SitPrintBackend         *print_backend,
						    SitPrinter              *printer);
SIT_AVAILABLE_IN_ALL
void        sit_print_backend_set_list_done        (SitPrintBackend         *backend);


/* Backend-only functions for SitPrinter */
SIT_AVAILABLE_IN_ALL
gboolean    sit_printer_is_new                (SitPrinter      *printer);
SIT_AVAILABLE_IN_ALL
void        sit_printer_set_accepts_pdf       (SitPrinter      *printer,
					       gboolean         val);
SIT_AVAILABLE_IN_ALL
void        sit_printer_set_accepts_ps        (SitPrinter      *printer,
					       gboolean         val);
SIT_AVAILABLE_IN_ALL
void        sit_printer_set_is_new            (SitPrinter      *printer,
					       gboolean         val);
SIT_AVAILABLE_IN_ALL
void        sit_printer_set_is_active         (SitPrinter      *printer,
					       gboolean         val);
SIT_AVAILABLE_IN_ALL
gboolean    sit_printer_set_is_paused         (SitPrinter      *printer,
					       gboolean         val);
SIT_AVAILABLE_IN_ALL
gboolean    sit_printer_set_is_accepting_jobs (SitPrinter      *printer,
					       gboolean         val);
SIT_AVAILABLE_IN_ALL
void        sit_printer_set_has_details       (SitPrinter      *printer,
					       gboolean         val);
SIT_AVAILABLE_IN_ALL
void        sit_printer_set_is_default        (SitPrinter      *printer,
					       gboolean         val);
SIT_AVAILABLE_IN_ALL
void        sit_printer_set_icon_name         (SitPrinter      *printer,
					       const char      *icon);
SIT_AVAILABLE_IN_ALL
gboolean    sit_printer_set_job_count         (SitPrinter      *printer,
					       int              count);
SIT_AVAILABLE_IN_ALL
gboolean    sit_printer_set_location          (SitPrinter      *printer,
					       const char      *location);
SIT_AVAILABLE_IN_ALL
gboolean    sit_printer_set_description       (SitPrinter      *printer,
					       const char      *description);
SIT_AVAILABLE_IN_ALL
gboolean    sit_printer_set_state_message     (SitPrinter      *printer,
					       const char      *message);

void        sit_print_backends_init (void);


G_END_DECLS

