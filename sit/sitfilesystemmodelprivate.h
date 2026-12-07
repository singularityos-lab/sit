/* GTK - The GIMP Toolkit
 * sitfilesystemmodelprivate.h: SitTreeModel wrapping a SitFileSystem
 * Copyright (C) 2003, Red Hat, Inc.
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

#include <gio/gio.h>
#include <sit/sitfilefilter.h>
#include <sit/deprecated/sitfilechooser.h>

G_BEGIN_DECLS

#define SIT_TYPE_FILE_SYSTEM_MODEL (sit_file_system_model_get_type ())
G_DECLARE_FINAL_TYPE (SitFileSystemModel, sit_file_system_model, SIT, FILE_SYSTEM_MODEL, GObject)

SitFileSystemModel *_sit_file_system_model_new              (void);
SitFileSystemModel *_sit_file_system_model_new_for_directory(GFile              *dir,
                                                             const char         *attributes);
GFile *             _sit_file_system_model_get_directory    (SitFileSystemModel *model);
GCancellable *      _sit_file_system_model_get_cancellable  (SitFileSystemModel *model);
GFileInfo *         _sit_file_system_model_get_info_for_file(SitFileSystemModel *model,
							     GFile              *file);

void                _sit_file_system_model_add_and_query_file  (SitFileSystemModel *model,
                                                                GFile              *file,
                                                                const char         *attributes);
void                _sit_file_system_model_add_and_query_files (SitFileSystemModel *model,
                                                                GList              *files,
                                                                const char         *attributes);
void                _sit_file_system_model_update_files     (SitFileSystemModel *model,
                                                             GList              *files,
                                                             GList              *infos);

void                _sit_file_system_model_set_show_hidden  (SitFileSystemModel *model,
							     gboolean            show_hidden);
void                _sit_file_system_model_set_show_folders (SitFileSystemModel *model,
							     gboolean            show_folders);
void                _sit_file_system_model_set_show_files   (SitFileSystemModel *model,
							     gboolean            show_files);
void                _sit_file_system_model_set_filter_folders (SitFileSystemModel *model,
							     gboolean            show_folders);

void                _sit_file_system_model_set_filter       (SitFileSystemModel *model,
                                                             SitFileFilter      *filter);

void                _sit_file_system_model_set_can_select_files (SitFileSystemModel   *model,
                                                                 gboolean              can_select);

G_END_DECLS

