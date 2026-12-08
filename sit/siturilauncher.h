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

#define SIT_TYPE_URI_LAUNCHER (sit_uri_launcher_get_type ())

SIT_AVAILABLE_IN_4_10
G_DECLARE_FINAL_TYPE (SitUriLauncher, sit_uri_launcher, SIT, URI_LAUNCHER, GObject)

SIT_AVAILABLE_IN_4_10
SitUriLauncher * sit_uri_launcher_new                         (const char          *uri);

SIT_AVAILABLE_IN_4_10
const char     * sit_uri_launcher_get_uri                     (SitUriLauncher      *self);
SIT_AVAILABLE_IN_4_10
void             sit_uri_launcher_set_uri                     (SitUriLauncher      *self,
                                                               const char          *uri);

SIT_AVAILABLE_IN_4_10
void             sit_uri_launcher_launch                      (SitUriLauncher      *self,
                                                               SitWindow           *parent,
                                                               GCancellable        *cancellable,
                                                               GAsyncReadyCallback  callback,
                                                               gpointer             user_data);

SIT_AVAILABLE_IN_4_10
gboolean         sit_uri_launcher_launch_finish               (SitUriLauncher      *self,
                                                               GAsyncResult        *result,
                                                               GError             **error);


SIT_AVAILABLE_IN_4_20
gboolean        sit_uri_launcher_can_launch                   (SitUriLauncher      *self,
                                                               SitWindow           *parent);

G_END_DECLS
