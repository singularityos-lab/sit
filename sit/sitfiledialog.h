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

#include <sit/display.h>
#include <sit/sitwindow.h>
#include <sit/sitfilefilter.h>

G_BEGIN_DECLS

#define SIT_TYPE_FILE_DIALOG (sit_file_dialog_get_type ())

SIT_AVAILABLE_IN_4_10
G_DECLARE_FINAL_TYPE (SitFileDialog, sit_file_dialog, SIT, FILE_DIALOG, GObject)

SIT_AVAILABLE_IN_4_10
SitFileDialog * sit_file_dialog_new                  (void);

SIT_AVAILABLE_IN_4_10
const char *    sit_file_dialog_get_title            (SitFileDialog        *self);

SIT_AVAILABLE_IN_4_10
void            sit_file_dialog_set_title            (SitFileDialog        *self,
                                                      const char           *title);

SIT_AVAILABLE_IN_4_10
gboolean        sit_file_dialog_get_modal            (SitFileDialog        *self);

SIT_AVAILABLE_IN_4_10
void            sit_file_dialog_set_modal            (SitFileDialog        *self,
                                                      gboolean              modal);

SIT_AVAILABLE_IN_4_10
GListModel *     sit_file_dialog_get_filters         (SitFileDialog        *self);

SIT_AVAILABLE_IN_4_10
void             sit_file_dialog_set_filters         (SitFileDialog        *self,
                                                      GListModel           *filters);

SIT_AVAILABLE_IN_4_10
SitFileFilter *  sit_file_dialog_get_default_filter  (SitFileDialog        *self);

SIT_AVAILABLE_IN_4_10
void             sit_file_dialog_set_default_filter  (SitFileDialog        *self,
                                                      SitFileFilter        *filter);

SIT_AVAILABLE_IN_4_10
GFile *          sit_file_dialog_get_initial_folder  (SitFileDialog        *self);

SIT_AVAILABLE_IN_4_10
void             sit_file_dialog_set_initial_folder  (SitFileDialog        *self,
                                                      GFile                *folder);

SIT_AVAILABLE_IN_4_10
const char *     sit_file_dialog_get_initial_name    (SitFileDialog        *self);

SIT_AVAILABLE_IN_4_10
void             sit_file_dialog_set_initial_name    (SitFileDialog        *self,
                                                      const char           *name);

SIT_AVAILABLE_IN_4_10
GFile *          sit_file_dialog_get_initial_file    (SitFileDialog        *self);

SIT_AVAILABLE_IN_4_10
void             sit_file_dialog_set_initial_file    (SitFileDialog        *self,
                                                      GFile                *file);

SIT_AVAILABLE_IN_4_10
const char *    sit_file_dialog_get_accept_label     (SitFileDialog        *self);

SIT_AVAILABLE_IN_4_10
void             sit_file_dialog_set_accept_label    (SitFileDialog        *self,
                                                      const char           *accept_label);

SIT_AVAILABLE_IN_4_10
void             sit_file_dialog_open                (SitFileDialog        *self,
                                                      SitWindow            *parent,
                                                      GCancellable         *cancellable,
                                                      GAsyncReadyCallback   callback,
                                                      gpointer              user_data);

SIT_AVAILABLE_IN_4_10
GFile *          sit_file_dialog_open_finish         (SitFileDialog        *self,
                                                      GAsyncResult         *result,
                                                      GError              **error);

SIT_AVAILABLE_IN_4_10
void             sit_file_dialog_select_folder       (SitFileDialog        *self,
                                                      SitWindow            *parent,
                                                      GCancellable         *cancellable,
                                                      GAsyncReadyCallback   callback,
                                                      gpointer              user_data);

SIT_AVAILABLE_IN_4_10
GFile *          sit_file_dialog_select_folder_finish
                                                     (SitFileDialog        *self,
                                                      GAsyncResult         *result,
                                                      GError              **error);

SIT_AVAILABLE_IN_4_10
void             sit_file_dialog_save                (SitFileDialog        *self,
                                                      SitWindow            *parent,
                                                      GCancellable         *cancellable,
                                                      GAsyncReadyCallback   callback,
                                                      gpointer              user_data);

SIT_AVAILABLE_IN_4_10
GFile *          sit_file_dialog_save_finish         (SitFileDialog        *self,
                                                      GAsyncResult         *result,
                                                      GError               **error);

SIT_AVAILABLE_IN_4_10
void             sit_file_dialog_open_multiple       (SitFileDialog        *self,
                                                      SitWindow            *parent,
                                                      GCancellable         *cancellable,
                                                      GAsyncReadyCallback   callback,
                                                      gpointer              user_data);

SIT_AVAILABLE_IN_4_10
GListModel *     sit_file_dialog_open_multiple_finish
                                                     (SitFileDialog        *self,
                                                      GAsyncResult         *result,
                                                      GError              **error);

SIT_AVAILABLE_IN_4_10
void             sit_file_dialog_select_multiple_folders
                                                     (SitFileDialog        *self,
                                                      SitWindow            *parent,
                                                      GCancellable         *cancellable,
                                                      GAsyncReadyCallback   callback,
                                                      gpointer              user_data);

SIT_AVAILABLE_IN_4_10
GListModel *     sit_file_dialog_select_multiple_folders_finish
                                                     (SitFileDialog        *self,
                                                      GAsyncResult         *result,
                                                      GError              **error);

SIT_AVAILABLE_IN_4_18
void             sit_file_dialog_open_text_file      (SitFileDialog        *self,
                                                      SitWindow            *parent,
                                                      GCancellable         *cancellable,
                                                      GAsyncReadyCallback   callback,
                                                      gpointer              user_data);

SIT_AVAILABLE_IN_4_18
GFile *          sit_file_dialog_open_text_file_finish (SitFileDialog        *self,
                                                        GAsyncResult         *result,
                                                        const char          **encoding,
                                                        GError              **error);

SIT_AVAILABLE_IN_4_18
void             sit_file_dialog_open_multiple_text_files
                                                     (SitFileDialog        *self,
                                                      SitWindow            *parent,
                                                      GCancellable         *cancellable,
                                                      GAsyncReadyCallback   callback,
                                                      gpointer              user_data);

SIT_AVAILABLE_IN_4_18
GListModel *     sit_file_dialog_open_multiple_text_files_finish
                                                     (SitFileDialog        *self,
                                                      GAsyncResult         *result,
                                                      const char          **encoding,
                                                      GError              **error);


SIT_AVAILABLE_IN_4_18
void             sit_file_dialog_save_text_file      (SitFileDialog        *self,
                                                      SitWindow            *parent,
                                                      GCancellable         *cancellable,
                                                      GAsyncReadyCallback   callback,
                                                      gpointer              user_data);

SIT_AVAILABLE_IN_4_18
GFile *          sit_file_dialog_save_text_file_finish (SitFileDialog        *self,
                                                        GAsyncResult         *result,
                                                        const char          **encoding,
                                                        const char          **line_ending,
                                                        GError              **error);

G_END_DECLS
