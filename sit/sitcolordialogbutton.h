/*
 * GTK - The GIMP Toolkit
 * Copyright (C) 2022 Red Hat, Inc.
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

#include <sit/sitbutton.h>
#include <sit/sitcolordialog.h>

G_BEGIN_DECLS

#define SIT_TYPE_COLOR_DIALOG_BUTTON (sit_color_dialog_button_get_type ())

SIT_AVAILABLE_IN_4_10
G_DECLARE_FINAL_TYPE (SitColorDialogButton, sit_color_dialog_button, SIT, COLOR_DIALOG_BUTTON, SitWidget)

SIT_AVAILABLE_IN_4_10
SitWidget *     sit_color_dialog_button_new             (SitColorDialog       *dialog);

SIT_AVAILABLE_IN_4_10
SitColorDialog *sit_color_dialog_button_get_dialog      (SitColorDialogButton *self);

SIT_AVAILABLE_IN_4_10
void            sit_color_dialog_button_set_dialog      (SitColorDialogButton *self,
                                                         SitColorDialog       *dialog);

SIT_AVAILABLE_IN_4_10
const SitRGBA * sit_color_dialog_button_get_rgba        (SitColorDialogButton *self);

SIT_AVAILABLE_IN_4_10
void            sit_color_dialog_button_set_rgba        (SitColorDialogButton *self,
                                                         const SitRGBA        *color);

G_END_DECLS
