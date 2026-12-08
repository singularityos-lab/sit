/* GTK - The GIMP Toolkit
 *
 * Copyright (C) 2022 Red Hat, Inc.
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

#include <gdk/gdk.h>
#include <sit/sitwindow.h>
#include <sit/print/sitprintsettings.h>
#include <sit/print/sitpagesetup.h>

G_BEGIN_DECLS

typedef struct _SitPrintSetup SitPrintSetup;

#define SIT_TYPE_PRINT_SETUP (sit_print_setup_get_type ())

GDK_AVAILABLE_IN_4_14
GType           sit_print_setup_get_type                (void) G_GNUC_CONST;

GDK_AVAILABLE_IN_4_14
SitPrintSetup  *sit_print_setup_ref                     (SitPrintSetup        *setup);

GDK_AVAILABLE_IN_4_14
void            sit_print_setup_unref                   (SitPrintSetup        *setup);

GDK_AVAILABLE_IN_4_14
SitPrintSettings *
                sit_print_setup_get_print_settings      (SitPrintSetup        *setup);

GDK_AVAILABLE_IN_4_14
SitPageSetup *  sit_print_setup_get_page_setup          (SitPrintSetup        *setup);


#define SIT_TYPE_PRINT_DIALOG (sit_print_dialog_get_type ())

GDK_AVAILABLE_IN_4_14
G_DECLARE_FINAL_TYPE (SitPrintDialog, sit_print_dialog, SIT, PRINT_DIALOG, GObject)

GDK_AVAILABLE_IN_4_14
SitPrintDialog *sit_print_dialog_new                    (void);

GDK_AVAILABLE_IN_4_14
const char *    sit_print_dialog_get_title              (SitPrintDialog       *self);

GDK_AVAILABLE_IN_4_14
void            sit_print_dialog_set_title              (SitPrintDialog       *self,
                                                         const char           *title);

GDK_AVAILABLE_IN_4_14
const char *    sit_print_dialog_get_accept_label       (SitPrintDialog       *self);

GDK_AVAILABLE_IN_4_14
void            sit_print_dialog_set_accept_label       (SitPrintDialog       *self,
                                                         const char           *accept_label);

GDK_AVAILABLE_IN_4_14
gboolean        sit_print_dialog_get_modal              (SitPrintDialog       *self);

GDK_AVAILABLE_IN_4_14
void            sit_print_dialog_set_modal              (SitPrintDialog       *self,
                                                         gboolean              modal);

GDK_AVAILABLE_IN_4_14
SitPageSetup *  sit_print_dialog_get_page_setup         (SitPrintDialog       *self);

GDK_AVAILABLE_IN_4_14
void            sit_print_dialog_set_page_setup         (SitPrintDialog       *self,
                                                         SitPageSetup         *page_setup);

GDK_AVAILABLE_IN_4_14
SitPrintSettings * sit_print_dialog_get_print_settings  (SitPrintDialog       *self);

GDK_AVAILABLE_IN_4_14
void               sit_print_dialog_set_print_settings  (SitPrintDialog       *self,
                                                         SitPrintSettings     *print_settings);

GDK_AVAILABLE_IN_4_14
void            sit_print_dialog_setup                  (SitPrintDialog       *self,
                                                         SitWindow            *parent,
                                                         GCancellable         *cancellable,
                                                         GAsyncReadyCallback   callback,
                                                         gpointer              user_data);

GDK_AVAILABLE_IN_4_14
SitPrintSetup  *sit_print_dialog_setup_finish           (SitPrintDialog       *self,
                                                         GAsyncResult         *result,
                                                         GError              **error);

GDK_AVAILABLE_IN_4_14
void            sit_print_dialog_print                  (SitPrintDialog       *self,
                                                         SitWindow            *parent,
                                                         SitPrintSetup        *setup,
                                                         GCancellable         *cancellable,
                                                         GAsyncReadyCallback   callback,
                                                         gpointer              user_data);

GDK_AVAILABLE_IN_4_14
GOutputStream * sit_print_dialog_print_finish           (SitPrintDialog       *self,
                                                         GAsyncResult         *result,
                                                         GError              **error);

GDK_AVAILABLE_IN_4_14
void            sit_print_dialog_print_file             (SitPrintDialog       *self,
                                                         SitWindow            *parent,
                                                         SitPrintSetup        *setup,
                                                         GFile                *file,
                                                         GCancellable         *cancellable,
                                                         GAsyncReadyCallback   callback,
                                                         gpointer              user_data);

GDK_AVAILABLE_IN_4_14
gboolean        sit_print_dialog_print_file_finish      (SitPrintDialog       *self,
                                                         GAsyncResult         *result,
                                                         GError              **error);

G_END_DECLS
