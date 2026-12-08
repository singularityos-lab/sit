/* SitPageSetupUnixDialog
 * Copyright (C) 2006 Alexander Larsson <alexl@redhat.com>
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

G_BEGIN_DECLS

#define SIT_TYPE_PAGE_SETUP_UNIX_DIALOG                  (sit_page_setup_unix_dialog_get_type ())
#define SIT_PAGE_SETUP_UNIX_DIALOG(obj)                  (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_PAGE_SETUP_UNIX_DIALOG, SitPageSetupUnixDialog))
#define SIT_IS_PAGE_SETUP_UNIX_DIALOG(obj)               (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_PAGE_SETUP_UNIX_DIALOG))


typedef struct _SitPageSetupUnixDialog SitPageSetupUnixDialog;


SIT_AVAILABLE_IN_ALL
GType 		  sit_page_setup_unix_dialog_get_type	        (void) G_GNUC_CONST;
SIT_AVAILABLE_IN_ALL
SitWidget *       sit_page_setup_unix_dialog_new                (const char             *title,
								 SitWindow              *parent);
SIT_AVAILABLE_IN_ALL
void              sit_page_setup_unix_dialog_set_page_setup     (SitPageSetupUnixDialog *dialog,
								 SitPageSetup           *page_setup);
SIT_AVAILABLE_IN_ALL
SitPageSetup *    sit_page_setup_unix_dialog_get_page_setup     (SitPageSetupUnixDialog *dialog);
SIT_AVAILABLE_IN_ALL
void              sit_page_setup_unix_dialog_set_print_settings (SitPageSetupUnixDialog *dialog,
								 SitPrintSettings       *print_settings);
SIT_AVAILABLE_IN_ALL
SitPrintSettings *sit_page_setup_unix_dialog_get_print_settings (SitPageSetupUnixDialog *dialog);

G_END_DECLS

