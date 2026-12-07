/* sitpathbarprivate.h
 * Copyright (C) 2004  Red Hat, Inc.,  Jonathan Blandford <jrb@gnome.org>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#include "sitwidget.h"

G_BEGIN_DECLS

#define SIT_TYPE_PATH_BAR    (sit_path_bar_get_type ())
#define SIT_PATH_BAR(obj)    (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_PATH_BAR, SitPathBar))
#define SIT_IS_PATH_BAR(obj) (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_PATH_BAR))

typedef struct _SitPathBar SitPathBar;

GDK_AVAILABLE_IN_ALL
GType    sit_path_bar_get_type (void) G_GNUC_CONST;
void     _sit_path_bar_set_file        (SitPathBar         *path_bar,
                                        GFile              *file,
                                        gboolean            keep_trail);
void     _sit_path_bar_up              (SitPathBar *path_bar);
void     _sit_path_bar_down            (SitPathBar *path_bar);

G_END_DECLS

