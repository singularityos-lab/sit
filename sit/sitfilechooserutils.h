/* GTK - The GIMP Toolkit
 * sitfilechooserutils.h: Private utility functions useful for
 *                        implementing a SitFileChooser interface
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

#include "sitfilechooserprivate.h"
#include "siticontheme.h"

G_BEGIN_DECLS

#define SIT_FILE_CHOOSER_DELEGATE_QUARK	  (_sit_file_chooser_delegate_get_quark ())

typedef enum {
  SIT_FILE_CHOOSER_PROP_FIRST                  = 0x1000,
  SIT_FILE_CHOOSER_PROP_ACTION                 = SIT_FILE_CHOOSER_PROP_FIRST,
  SIT_FILE_CHOOSER_PROP_FILTER,
  SIT_FILE_CHOOSER_PROP_SELECT_MULTIPLE,
  SIT_FILE_CHOOSER_PROP_CREATE_FOLDERS,
  SIT_FILE_CHOOSER_PROP_FILTERS,
  SIT_FILE_CHOOSER_PROP_SHORTCUT_FOLDERS,
  SIT_FILE_CHOOSER_PROP_LAST                   = SIT_FILE_CHOOSER_PROP_SHORTCUT_FOLDERS
} SitFileChooserProp;

void _sit_file_chooser_install_properties (GObjectClass *klass);

void _sit_file_chooser_delegate_iface_init (SitFileChooserIface *iface);
void _sit_file_chooser_set_delegate        (SitFileChooser *receiver,
					    SitFileChooser *delegate);

GQuark _sit_file_chooser_delegate_get_quark (void) G_GNUC_CONST;

GSettings *_sit_file_chooser_get_settings_for_widget (SitWidget *widget);

char * _sit_file_chooser_label_for_file (GFile *file);

gboolean        _sit_file_info_consider_as_directory (GFileInfo *info);
gboolean        _sit_file_has_native_path (GFile *file);
gboolean        _sit_file_consider_as_remote (GFile *file);
GIcon *         _sit_file_info_get_icon    (GFileInfo    *info,
                                            int           icon_size,
                                            int           scale,
                                            SitIconTheme *icon_theme);

GFile *         _sit_file_info_get_file (GFileInfo *info);

G_END_DECLS

