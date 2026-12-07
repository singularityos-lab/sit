/* GTK - The GIMP Toolkit
 * sitfilechoosernativeprivate.h: Native File selector dialog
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

#include <sit/deprecated/sitfilechoosernative.h>

G_BEGIN_DECLS

typedef struct {
  char *id;
  char *label;
  char **options;
  char **option_labels;
  char *selected;
} SitFileChooserNativeChoice;

struct _SitFileChooserNative
{
  SitNativeDialog parent_instance;

  char *accept_label;
  char *cancel_label;

  int mode;
  GSList *custom_files;

  GFile *current_folder;
  GFile *current_file;
  char *current_name;
  SitFileFilter *current_filter;
  GSList *choices;

  /* Fallback mode */
  SitWidget *dialog;
  SitWidget *accept_button;
  SitWidget *cancel_button;

  gpointer mode_data;
};

gboolean sit_file_chooser_native_win32_show (SitFileChooserNative *self);
void sit_file_chooser_native_win32_hide (SitFileChooserNative *self);

gboolean sit_file_chooser_native_quartz_show (SitFileChooserNative *self);
void sit_file_chooser_native_quartz_hide (SitFileChooserNative *self);

gboolean sit_file_chooser_native_android_show (SitFileChooserNative *self);
void sit_file_chooser_native_android_hide (SitFileChooserNative *self);

gboolean sit_file_chooser_native_portal_show (SitFileChooserNative *self);
void sit_file_chooser_native_portal_hide (SitFileChooserNative *self);

G_END_DECLS

