/* SitPrintJob
 * Copyright (C) 2006 Red Hat,Inc.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.	 See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#if !defined (__SIT_UNIX_PRINT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/situnixprint.h> can be included directly."
#endif

#include <cairo.h>

#include <sit/sit.h>
#include <sit/print/sitprinter.h>

G_BEGIN_DECLS

#define SIT_TYPE_PRINT_JOB                  (sit_print_job_get_type ())
#define SIT_PRINT_JOB(obj)                  (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_PRINT_JOB, SitPrintJob))
#define SIT_IS_PRINT_JOB(obj)               (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_PRINT_JOB))

typedef struct _SitPrintJob          SitPrintJob;

/**
 * SitPrintJobCompleteFunc:
 * @print_job: the `SitPrintJob`
 * @user_data: user data that has been passed to sit_print_job_send()
 * @error: a `GError` that contains error information if the sending
 *   of the print job failed, otherwise %NULL
 *
 * The type of callback that is passed to sit_print_job_send().
 *
 * It is called when the print job has been completely sent.
 */
typedef void (*SitPrintJobCompleteFunc) (SitPrintJob  *print_job,
                                         gpointer      user_data,
                                         const GError *error);


SIT_AVAILABLE_IN_ALL
GType                    sit_print_job_get_type               (void) G_GNUC_CONST;
SIT_AVAILABLE_IN_ALL
SitPrintJob             *sit_print_job_new                    (const char               *title,
							       SitPrinter               *printer,
							       SitPrintSettings         *settings,
							       SitPageSetup             *page_setup);
SIT_AVAILABLE_IN_ALL
SitPrintSettings        *sit_print_job_get_settings           (SitPrintJob              *job);
SIT_AVAILABLE_IN_ALL
SitPrinter              *sit_print_job_get_printer            (SitPrintJob              *job);
SIT_AVAILABLE_IN_ALL
const char *            sit_print_job_get_title              (SitPrintJob              *job);
SIT_AVAILABLE_IN_ALL
SitPrintStatus           sit_print_job_get_status             (SitPrintJob              *job);
SIT_AVAILABLE_IN_ALL
gboolean                 sit_print_job_set_source_file        (SitPrintJob              *job,
							       const char               *filename,
							       GError                  **error);
SIT_AVAILABLE_IN_ALL
gboolean                 sit_print_job_set_source_fd          (SitPrintJob              *job,
							       int                       fd,
							       GError                  **error);
SIT_AVAILABLE_IN_ALL
cairo_surface_t         *sit_print_job_get_surface            (SitPrintJob              *job,
							       GError                  **error);
SIT_AVAILABLE_IN_ALL
void                     sit_print_job_set_track_print_status (SitPrintJob              *job,
							       gboolean                  track_status);
SIT_AVAILABLE_IN_ALL
gboolean                 sit_print_job_get_track_print_status (SitPrintJob              *job);
SIT_AVAILABLE_IN_ALL
void                     sit_print_job_send                   (SitPrintJob              *job,
							       SitPrintJobCompleteFunc   callback,
							       gpointer                  user_data,
							       GDestroyNotify            dnotify);

SIT_AVAILABLE_IN_ALL
SitPrintPages     sit_print_job_get_pages       (SitPrintJob       *job);
SIT_AVAILABLE_IN_ALL
void              sit_print_job_set_pages       (SitPrintJob       *job,
                                                 SitPrintPages      pages);
SIT_AVAILABLE_IN_ALL
SitPageRange *    sit_print_job_get_page_ranges (SitPrintJob       *job,
                                                 int               *n_ranges);
SIT_AVAILABLE_IN_ALL
void              sit_print_job_set_page_ranges (SitPrintJob       *job,
                                                 SitPageRange      *ranges,
                                                 int                n_ranges);
SIT_AVAILABLE_IN_ALL
SitPageSet        sit_print_job_get_page_set    (SitPrintJob       *job);
SIT_AVAILABLE_IN_ALL
void              sit_print_job_set_page_set    (SitPrintJob       *job,
                                                 SitPageSet         page_set);
SIT_AVAILABLE_IN_ALL
int               sit_print_job_get_num_copies  (SitPrintJob       *job);
SIT_AVAILABLE_IN_ALL
void              sit_print_job_set_num_copies  (SitPrintJob       *job,
                                                 int                num_copies);
SIT_AVAILABLE_IN_ALL
double            sit_print_job_get_scale       (SitPrintJob       *job);
SIT_AVAILABLE_IN_ALL
void              sit_print_job_set_scale       (SitPrintJob       *job,
                                                 double             scale);
SIT_AVAILABLE_IN_ALL
guint             sit_print_job_get_n_up        (SitPrintJob       *job);
SIT_AVAILABLE_IN_ALL
void              sit_print_job_set_n_up        (SitPrintJob       *job,
                                                 guint              n_up);
SIT_AVAILABLE_IN_ALL
SitNumberUpLayout sit_print_job_get_n_up_layout (SitPrintJob       *job);
SIT_AVAILABLE_IN_ALL
void              sit_print_job_set_n_up_layout (SitPrintJob       *job,
                                                 SitNumberUpLayout  layout);
SIT_AVAILABLE_IN_ALL
gboolean          sit_print_job_get_rotate      (SitPrintJob       *job);
SIT_AVAILABLE_IN_ALL
void              sit_print_job_set_rotate      (SitPrintJob       *job,
                                                 gboolean           rotate);
SIT_AVAILABLE_IN_ALL
gboolean          sit_print_job_get_collate     (SitPrintJob       *job);
SIT_AVAILABLE_IN_ALL
void              sit_print_job_set_collate     (SitPrintJob       *job,
                                                 gboolean           collate);
SIT_AVAILABLE_IN_ALL
gboolean          sit_print_job_get_reverse     (SitPrintJob       *job);
SIT_AVAILABLE_IN_ALL
void              sit_print_job_set_reverse     (SitPrintJob       *job,
                                                 gboolean           reverse);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitPrintJob, g_object_unref)

G_END_DECLS

