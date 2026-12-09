/*
 * GTK - The GIMP Toolkit
 * Copyright (C) 2008  Jaap Haitsma <jaap@haitsma.org>
 *
 * All rights reserved.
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

#include <sit/sitwindow.h>

G_BEGIN_DECLS

SIT_DEPRECATED_IN_4_10_FOR(sit_uri_launcher_launch)
void sit_show_uri_full (SitWindow           *parent,
                        const char          *uri,
                        guint32              timestamp,
                        GCancellable        *cancellable,
                        GAsyncReadyCallback  callback,
                        gpointer             user_data);

SIT_DEPRECATED_IN_4_10_FOR(sit_uri_launcher_launch)
gboolean sit_show_uri_full_finish (SitWindow     *parent,
                                   GAsyncResult  *result,
                                   GError       **error);

SIT_DEPRECATED_IN_4_10_FOR(sit_uri_launcher_launch)
void sit_show_uri (SitWindow  *parent,
                   const char *uri,
                   guint32     timestamp);

G_END_DECLS

