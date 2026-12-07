/*
 * GTK - The GIMP Toolkit
 * Copyright (C) 2018 Red Hat, Inc.
 * All rights reserved.
 *
 * This Library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public License as
 * published by the Free Software Foundation; either version 2 of the
 * License, or (at your option) any later version.
 *
 * This Library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once


#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitwindow.h>

G_BEGIN_DECLS


#define SIT_TYPE_COLOR_PICKER             (sit_color_picker_get_type ())
#define SIT_COLOR_PICKER(o)               (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_COLOR_PICKER, SitColorPicker))
#define SIT_IS_COLOR_PICKER(o)            (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_COLOR_PICKER))
#define SIT_COLOR_PICKER_GET_INTERFACE(o) (G_TYPE_INSTANCE_GET_INTERFACE ((o), SIT_TYPE_COLOR_PICKER, SitColorPickerInterface))


typedef struct _SitColorPicker            SitColorPicker;
typedef struct _SitColorPickerInterface   SitColorPickerInterface;

struct _SitColorPickerInterface {
  GTypeInterface g_iface;

  void (* pick)             (SitColorPicker      *picker,
                             GAsyncReadyCallback  callback,
                             gpointer             user_data);

  GdkRGBA * (* pick_finish) (SitColorPicker      *picker,
                             GAsyncResult        *res,
                             GError             **error);
};

GType            sit_color_picker_get_type    (void) G_GNUC_CONST;
SitColorPicker * sit_color_picker_new         (void);
void             sit_color_picker_pick        (SitColorPicker       *picker,
                                               GAsyncReadyCallback   callback,
                                               gpointer              user_data);
GdkRGBA *        sit_color_picker_pick_finish (SitColorPicker       *picker,
                                               GAsyncResult         *res,
                                               GError              **error);

G_END_DECLS

