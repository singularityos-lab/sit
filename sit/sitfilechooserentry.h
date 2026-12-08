/* GTK - The GIMP Toolkit
 * sitfilechooserentry.h: Entry with filename completion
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

#include "deprecated/sitfilechooser.h"

G_BEGIN_DECLS

#define SIT_TYPE_FILE_CHOOSER_ENTRY    (_sit_file_chooser_entry_get_type ())
#define SIT_FILE_CHOOSER_ENTRY(obj)    (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_FILE_CHOOSER_ENTRY, SitFileChooserEntry))
#define SIT_IS_FILE_CHOOSER_ENTRY(obj) (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_FILE_CHOOSER_ENTRY))

typedef struct _SitFileChooserEntry      SitFileChooserEntry;

GType              _sit_file_chooser_entry_get_type           (void) G_GNUC_CONST;
SitWidget *        _sit_file_chooser_entry_new                (gboolean             eat_tab,
                                                               gboolean             eat_escape);
void               _sit_file_chooser_entry_set_action         (SitFileChooserEntry *chooser_entry,
							       SitFileChooserAction action);
SitFileChooserAction _sit_file_chooser_entry_get_action       (SitFileChooserEntry *chooser_entry);
void               _sit_file_chooser_entry_set_base_folder    (SitFileChooserEntry *chooser_entry,
							       GFile               *folder);
GFile *            _sit_file_chooser_entry_get_current_folder (SitFileChooserEntry *chooser_entry);
const char *      _sit_file_chooser_entry_get_file_part      (SitFileChooserEntry *chooser_entry);
gboolean           _sit_file_chooser_entry_get_is_folder      (SitFileChooserEntry *chooser_entry,
							       GFile               *file);
void               _sit_file_chooser_entry_select_filename    (SitFileChooserEntry *chooser_entry);
void               _sit_file_chooser_entry_set_file_filter    (SitFileChooserEntry *chooser_entry,
                                                               SitFileFilter       *filter);
void               sit_file_chooser_entry_set_text            (SitFileChooserEntry *entry,
                                                               const char          *text);

G_END_DECLS

