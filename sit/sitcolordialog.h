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

#define SIT_TYPE_COLOR_DIALOG (sit_color_dialog_get_type ())

SIT_AVAILABLE_IN_4_10
G_DECLARE_FINAL_TYPE (SitColorDialog, sit_color_dialog, SIT, COLOR_DIALOG, GObject)

SIT_AVAILABLE_IN_4_10
SitColorDialog *sit_color_dialog_new                    (void);

SIT_AVAILABLE_IN_4_10
const char *    sit_color_dialog_get_title              (SitColorDialog       *self);

SIT_AVAILABLE_IN_4_10
void            sit_color_dialog_set_title              (SitColorDialog       *self,
                                                         const char           *title);

SIT_AVAILABLE_IN_4_10
gboolean        sit_color_dialog_get_modal              (SitColorDialog       *self);

SIT_AVAILABLE_IN_4_10
void            sit_color_dialog_set_modal              (SitColorDialog       *self,
                                                         gboolean              modal);

SIT_AVAILABLE_IN_4_10
gboolean        sit_color_dialog_get_with_alpha         (SitColorDialog       *self);

SIT_AVAILABLE_IN_4_10
void            sit_color_dialog_set_with_alpha         (SitColorDialog       *self,
                                                         gboolean              with_alpha);

SIT_AVAILABLE_IN_4_10
void            sit_color_dialog_choose_rgba            (SitColorDialog       *self,
                                                         SitWindow            *parent,
                                                         const SitRGBA        *initial_color,
                                                         GCancellable         *cancellable,
                                                         GAsyncReadyCallback   callback,
                                                         gpointer              user_data);

SIT_AVAILABLE_IN_4_10
SitRGBA *       sit_color_dialog_choose_rgba_finish     (SitColorDialog        *self,
                                                         GAsyncResult          *result,
                                                         GError               **error);

G_END_DECLS
