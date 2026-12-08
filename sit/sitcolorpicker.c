/* GTK - The GIMP Toolkit
 * Copyright (C) 2018, Red Hat, Inc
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

#include "config.h"

#include "sitcolorpickerprivate.h"
#include "sitcolorpickerportalprivate.h"
#include "sitcolorpickershellprivate.h"
#include "sitcolorpickerkwinprivate.h"

#ifdef __APPLE__
#include "sitcolorpickerquartzprivate.h"
#endif

#ifdef G_OS_WIN32
#include "sitcolorpickerwin32private.h"
#endif

#include <gio/gio.h>


G_DEFINE_INTERFACE_WITH_CODE (SitColorPicker, sit_color_picker, G_TYPE_OBJECT,
                              g_type_interface_add_prerequisite (g_define_type_id, G_TYPE_INITABLE);)

static void
sit_color_picker_default_init (SitColorPickerInterface *iface)
{
}

void
sit_color_picker_pick (SitColorPicker      *picker,
                       GAsyncReadyCallback  callback,
                       gpointer             user_data)
{
  SIT_COLOR_PICKER_GET_INTERFACE (picker)->pick (picker, callback, user_data);
}

GdkRGBA *
sit_color_picker_pick_finish (SitColorPicker  *picker,
                              GAsyncResult    *res,
                              GError         **error)
{
  return SIT_COLOR_PICKER_GET_INTERFACE (picker)->pick_finish (picker, res, error);
}

SitColorPicker *
sit_color_picker_new (void)
{
  SitColorPicker *picker = NULL;

#if defined (G_OS_UNIX) && !defined(__APPLE__)
  if (!picker)
    picker = sit_color_picker_portal_new ();
  if (!picker)
    picker = sit_color_picker_shell_new ();
  if (!picker)
    picker = sit_color_picker_kwin_new ();
#elif defined (__APPLE__)
  if (!picker)
    picker = sit_color_picker_quartz_new ();
#elif defined (G_OS_WIN32)
  if (!picker)
    picker = sit_color_picker_win32_new ();
#endif

  if (!picker)
    g_debug ("No suitable SitColorPicker implementation");
  else
    g_debug ("Using %s for picking colors", G_OBJECT_TYPE_NAME (picker));

  return picker;
}

