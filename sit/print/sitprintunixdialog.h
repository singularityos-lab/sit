/* SitPrintUnixDialog
 * Copyright (C) 2006 John (J5) Palmieri <johnp@redhat.com>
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

#include <sit/sit.h>
#include <sit/print/sitprinter.h>
#include <sit/print/sitprintjob.h>

G_BEGIN_DECLS

#define SIT_TYPE_PRINT_UNIX_DIALOG                  (sit_print_unix_dialog_get_type ())
#define SIT_PRINT_UNIX_DIALOG(obj)                  (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_PRINT_UNIX_DIALOG, SitPrintUnixDialog))
#define SIT_IS_PRINT_UNIX_DIALOG(obj)               (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_PRINT_UNIX_DIALOG))


typedef struct _SitPrintUnixDialog SitPrintUnixDialog;


GDK_AVAILABLE_IN_ALL
GType                sit_print_unix_dialog_get_type                (void) G_GNUC_CONST;
GDK_AVAILABLE_IN_ALL
SitWidget *          sit_print_unix_dialog_new                     (const char *title,
                                                                    SitWindow   *parent);

GDK_AVAILABLE_IN_ALL
void                 sit_print_unix_dialog_set_page_setup          (SitPrintUnixDialog *dialog,
								    SitPageSetup       *page_setup);
GDK_AVAILABLE_IN_ALL
SitPageSetup *       sit_print_unix_dialog_get_page_setup          (SitPrintUnixDialog *dialog);
GDK_AVAILABLE_IN_ALL
void                 sit_print_unix_dialog_set_current_page        (SitPrintUnixDialog *dialog,
								    int                 current_page);
GDK_AVAILABLE_IN_ALL
int                  sit_print_unix_dialog_get_current_page        (SitPrintUnixDialog *dialog);
GDK_AVAILABLE_IN_ALL
void                 sit_print_unix_dialog_set_settings            (SitPrintUnixDialog *dialog,
								    SitPrintSettings   *settings);
GDK_AVAILABLE_IN_ALL
SitPrintSettings *   sit_print_unix_dialog_get_settings            (SitPrintUnixDialog *dialog);
GDK_AVAILABLE_IN_ALL
SitPrinter *         sit_print_unix_dialog_get_selected_printer    (SitPrintUnixDialog *dialog);
GDK_AVAILABLE_IN_ALL
void                 sit_print_unix_dialog_add_custom_tab          (SitPrintUnixDialog *dialog,
								    SitWidget          *child,
								    SitWidget          *tab_label);
GDK_AVAILABLE_IN_ALL
void                 sit_print_unix_dialog_set_manual_capabilities (SitPrintUnixDialog *dialog,
								    SitPrintCapabilities capabilities);
GDK_AVAILABLE_IN_ALL
SitPrintCapabilities sit_print_unix_dialog_get_manual_capabilities (SitPrintUnixDialog  *dialog);
GDK_AVAILABLE_IN_ALL
void                 sit_print_unix_dialog_set_support_selection   (SitPrintUnixDialog  *dialog,
								    gboolean             support_selection);
GDK_AVAILABLE_IN_ALL
gboolean             sit_print_unix_dialog_get_support_selection   (SitPrintUnixDialog  *dialog);
GDK_AVAILABLE_IN_ALL
void                 sit_print_unix_dialog_set_has_selection       (SitPrintUnixDialog  *dialog,
								    gboolean             has_selection);
GDK_AVAILABLE_IN_ALL
gboolean             sit_print_unix_dialog_get_has_selection       (SitPrintUnixDialog  *dialog);
GDK_AVAILABLE_IN_ALL
void                 sit_print_unix_dialog_set_embed_page_setup    (SitPrintUnixDialog *dialog,
								    gboolean            embed);
GDK_AVAILABLE_IN_ALL
gboolean             sit_print_unix_dialog_get_embed_page_setup    (SitPrintUnixDialog *dialog);
GDK_AVAILABLE_IN_ALL
gboolean             sit_print_unix_dialog_get_page_setup_set      (SitPrintUnixDialog *dialog);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitPrintUnixDialog, g_object_unref)

G_END_DECLS

