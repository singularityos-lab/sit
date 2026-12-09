/* GTK - The GIMP Toolkit
 * sitfilechoosernative.h: Native File selector dialog
 * Copyright (C) 2015, Red Hat, Inc.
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

#include <sit/deprecated/sitfilechooser.h>
#include <sit/sitnativedialog.h>

G_BEGIN_DECLS

#define SIT_TYPE_FILE_CHOOSER_NATIVE             (sit_file_chooser_native_get_type ())

SIT_AVAILABLE_IN_ALL
G_DECLARE_FINAL_TYPE (SitFileChooserNative, sit_file_chooser_native, SIT, FILE_CHOOSER_NATIVE, SitNativeDialog)

SIT_DEPRECATED_IN_4_10
SitFileChooserNative *sit_file_chooser_native_new (const char           *title,
                                                   SitWindow            *parent,
                                                   SitFileChooserAction  action,
                                                   const char           *accept_label,
                                                   const char           *cancel_label);

SIT_DEPRECATED_IN_4_10
const char *sit_file_chooser_native_get_accept_label (SitFileChooserNative *self);
SIT_DEPRECATED_IN_4_10
void        sit_file_chooser_native_set_accept_label (SitFileChooserNative *self,
                                                      const char           *accept_label);
SIT_DEPRECATED_IN_4_10
const char *sit_file_chooser_native_get_cancel_label (SitFileChooserNative *self);
SIT_DEPRECATED_IN_4_10
void        sit_file_chooser_native_set_cancel_label (SitFileChooserNative *self,
                                                      const char           *cancel_label);

G_END_DECLS

