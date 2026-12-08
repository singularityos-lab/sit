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

G_BEGIN_DECLS

#define SIT_TYPE_FILE_LAUNCHER (sit_file_launcher_get_type ())

SIT_AVAILABLE_IN_4_10
G_DECLARE_FINAL_TYPE (SitFileLauncher, sit_file_launcher, SIT, FILE_LAUNCHER, GObject)

SIT_AVAILABLE_IN_4_10
SitFileLauncher * sit_file_launcher_new                          (GFile               *file);

SIT_AVAILABLE_IN_4_10
GFile           * sit_file_launcher_get_file                     (SitFileLauncher     *self);
SIT_AVAILABLE_IN_4_10
void              sit_file_launcher_set_file                     (SitFileLauncher     *self,
                                                                  GFile               *file);
SIT_AVAILABLE_IN_4_12
gboolean          sit_file_launcher_get_always_ask               (SitFileLauncher     *self);
SIT_AVAILABLE_IN_4_12
void              sit_file_launcher_set_always_ask               (SitFileLauncher     *self,
                                                                  gboolean             always_ask);

SIT_AVAILABLE_IN_4_14
gboolean          sit_file_launcher_get_writable                 (SitFileLauncher     *self);
SIT_AVAILABLE_IN_4_14
void              sit_file_launcher_set_writable                 (SitFileLauncher     *self,
                                                                  gboolean             writable);
SIT_AVAILABLE_IN_4_10
void             sit_file_launcher_launch                        (SitFileLauncher     *self,
                                                                  SitWindow           *parent,
                                                                  GCancellable        *cancellable,
                                                                  GAsyncReadyCallback  callback,
                                                                  gpointer             user_data);

SIT_AVAILABLE_IN_4_10
gboolean         sit_file_launcher_launch_finish                 (SitFileLauncher     *self,
                                                                  GAsyncResult        *result,
                                                                  GError             **error);

SIT_AVAILABLE_IN_4_10
void             sit_file_launcher_open_containing_folder        (SitFileLauncher     *self,
                                                                  SitWindow           *parent,
                                                                  GCancellable        *cancellable,
                                                                  GAsyncReadyCallback  callback,
                                                                  gpointer             user_data);

SIT_AVAILABLE_IN_4_10
gboolean         sit_file_launcher_open_containing_folder_finish (SitFileLauncher     *self,
                                                                  GAsyncResult        *result,
                                                                  GError             **error);

G_END_DECLS
