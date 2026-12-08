/* GTK - The GIMP Toolkit
 * sitfilechooser.h: Abstract interface for file selector GUIs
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

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitfilefilter.h>
#include <sit/sitwidget.h>

G_BEGIN_DECLS

#define SIT_TYPE_FILE_CHOOSER             (sit_file_chooser_get_type ())
#define SIT_FILE_CHOOSER(obj)             (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_FILE_CHOOSER, SitFileChooser))
#define SIT_IS_FILE_CHOOSER(obj)          (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_FILE_CHOOSER))

typedef struct _SitFileChooser      SitFileChooser;

/**
 * SitFileChooserAction:
 * @SIT_FILE_CHOOSER_ACTION_OPEN: Indicates open mode.  The file chooser
 *  will only let the user pick an existing file.
 * @SIT_FILE_CHOOSER_ACTION_SAVE: Indicates save mode.  The file chooser
 *  will let the user pick an existing file, or type in a new
 *  filename.
 * @SIT_FILE_CHOOSER_ACTION_SELECT_FOLDER: Indicates an Open mode for
 *  selecting folders.  The file chooser will let the user pick an
 *  existing folder.
 *
 * Describes whether a `SitFileChooser` is being used to open existing files
 * or to save to a possibly new file.
 */
typedef enum
{
  SIT_FILE_CHOOSER_ACTION_OPEN,
  SIT_FILE_CHOOSER_ACTION_SAVE,
  SIT_FILE_CHOOSER_ACTION_SELECT_FOLDER
} SitFileChooserAction;

GDK_AVAILABLE_IN_ALL
GType sit_file_chooser_get_type (void) G_GNUC_CONST;

/* GError enumeration for SitFileChooser */
/**
 * SIT_FILE_CHOOSER_ERROR:
 *
 * Used to get the `GError` quark for `SitFileChooser` errors.
 *
 * Deprecated: 4.10: There is no replacement
 */
#define SIT_FILE_CHOOSER_ERROR (sit_file_chooser_error_quark ())

/**
 * SitFileChooserError:
 * @SIT_FILE_CHOOSER_ERROR_NONEXISTENT: Indicates that a file does not exist.
 * @SIT_FILE_CHOOSER_ERROR_BAD_FILENAME: Indicates a malformed filename.
 * @SIT_FILE_CHOOSER_ERROR_ALREADY_EXISTS: Indicates a duplicate path (e.g. when
 *  adding a bookmark).
 * @SIT_FILE_CHOOSER_ERROR_INCOMPLETE_HOSTNAME: Indicates an incomplete hostname
 *  (e.g. "http://foo" without a slash after that).
 *
 * These identify the various errors that can occur while calling
 * `SitFileChooser` functions.
 *
 * Deprecated: 4.20: There is no replacement
 */
typedef enum {
  SIT_FILE_CHOOSER_ERROR_NONEXISTENT,
  SIT_FILE_CHOOSER_ERROR_BAD_FILENAME,
  SIT_FILE_CHOOSER_ERROR_ALREADY_EXISTS,
  SIT_FILE_CHOOSER_ERROR_INCOMPLETE_HOSTNAME
} SitFileChooserError;

GDK_DEPRECATED_IN_4_10
GQuark sit_file_chooser_error_quark (void);

/* Configuration */

GDK_DEPRECATED_IN_4_10
void                 sit_file_chooser_set_action          (SitFileChooser       *chooser,
                                                           SitFileChooserAction  action);
GDK_DEPRECATED_IN_4_10
SitFileChooserAction sit_file_chooser_get_action          (SitFileChooser       *chooser);
GDK_DEPRECATED_IN_4_10
void                 sit_file_chooser_set_select_multiple (SitFileChooser       *chooser,
                                                           gboolean              select_multiple);
GDK_DEPRECATED_IN_4_10
gboolean             sit_file_chooser_get_select_multiple (SitFileChooser       *chooser);
GDK_DEPRECATED_IN_4_10
void                 sit_file_chooser_set_create_folders  (SitFileChooser       *chooser,
                                                           gboolean              create_folders);
GDK_DEPRECATED_IN_4_10
gboolean             sit_file_chooser_get_create_folders  (SitFileChooser       *chooser);

/* Suggested name for the Save-type actions */

GDK_DEPRECATED_IN_4_10
void                 sit_file_chooser_set_current_name    (SitFileChooser       *chooser,
                                                           const char           *name);
GDK_DEPRECATED_IN_4_10
char *               sit_file_chooser_get_current_name    (SitFileChooser       *chooser);

/* GFile manipulation */

GDK_DEPRECATED_IN_4_10
GFile *              sit_file_chooser_get_file            (SitFileChooser       *chooser);
GDK_DEPRECATED_IN_4_10
gboolean             sit_file_chooser_set_file            (SitFileChooser       *chooser,
                                                           GFile                *file,
                                                           GError              **error);
GDK_DEPRECATED_IN_4_10
GListModel *         sit_file_chooser_get_files           (SitFileChooser       *chooser);
GDK_DEPRECATED_IN_4_10
gboolean             sit_file_chooser_set_current_folder  (SitFileChooser       *chooser,
                                                           GFile                *file,
                                                           GError              **error);
GDK_DEPRECATED_IN_4_10
GFile *              sit_file_chooser_get_current_folder  (SitFileChooser       *chooser);

/* List of user selectable filters */

GDK_DEPRECATED_IN_4_10
void                 sit_file_chooser_add_filter          (SitFileChooser       *chooser,
                                                           SitFileFilter        *filter);
GDK_DEPRECATED_IN_4_10
void                 sit_file_chooser_remove_filter       (SitFileChooser       *chooser,
                                                           SitFileFilter        *filter);
GDK_DEPRECATED_IN_4_10
GListModel *         sit_file_chooser_get_filters         (SitFileChooser       *chooser);

/* Current filter */

GDK_DEPRECATED_IN_4_10
void                 sit_file_chooser_set_filter          (SitFileChooser       *chooser,
                                                           SitFileFilter        *filter);
GDK_DEPRECATED_IN_4_10
SitFileFilter *      sit_file_chooser_get_filter          (SitFileChooser       *chooser);

/* Per-application shortcut folders */

GDK_DEPRECATED_IN_4_10
gboolean             sit_file_chooser_add_shortcut_folder (SitFileChooser       *chooser,
                                                           GFile                *folder,
                                                           GError              **error);
GDK_DEPRECATED_IN_4_10
gboolean             sit_file_chooser_remove_shortcut_folder
                                                          (SitFileChooser       *chooser,
                                                           GFile                *folder,
                                                           GError              **error);
GDK_DEPRECATED_IN_4_10
GListModel *         sit_file_chooser_get_shortcut_folders (SitFileChooser      *chooser);

/* Custom widgets */

GDK_DEPRECATED_IN_4_10
void                 sit_file_chooser_add_choice           (SitFileChooser      *chooser,
                                                            const char          *id,
                                                            const char          *label,
                                                            const char         **options,
                                                            const char         **option_labels);
GDK_DEPRECATED_IN_4_10
void                 sit_file_chooser_remove_choice        (SitFileChooser      *chooser,
                                                            const char          *id);
GDK_DEPRECATED_IN_4_10
void                 sit_file_chooser_set_choice           (SitFileChooser      *chooser,
                                                            const char          *id,
                                                            const char          *option);
GDK_DEPRECATED_IN_4_10
const char *         sit_file_chooser_get_choice           (SitFileChooser      *chooser,
                                                            const char          *id);

G_END_DECLS

