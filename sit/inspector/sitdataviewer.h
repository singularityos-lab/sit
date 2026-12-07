/*
 * Copyright © 2021 Benjamin Otte
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Authors: Benjamin Otte <otte@gnome.org>
 */

#pragma once

#include <sit/sitwidget.h>

G_BEGIN_DECLS

#define SIT_TYPE_DATA_VIEWER         (sit_data_viewer_get_type ())

G_DECLARE_FINAL_TYPE (SitDataViewer, sit_data_viewer, SIT, DATA_VIEWER, SitWidget)

SitWidget *     sit_data_viewer_new                             (void);

gboolean        sit_data_viewer_is_loading                      (SitDataViewer          *self);

void            sit_data_viewer_reset                           (SitDataViewer          *self);

void            sit_data_viewer_load_value                      (SitDataViewer          *self,
                                                                 const GValue           *value);
void            sit_data_viewer_load_stream                     (SitDataViewer          *self,
                                                                 GInputStream           *stream,
                                                                 const char             *mime_type);
void            sit_data_viewer_load_error                      (SitDataViewer          *self,
                                                                 GError                 *error);

G_END_DECLS

