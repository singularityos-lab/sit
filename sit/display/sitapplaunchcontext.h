/* sitapplaunchcontext.h - Sit+ implementation for GAppLaunchContext
 *
 * Copyright (C) 2007 Red Hat, Inc.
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
 *
 * Author: Alexander Larsson <alexl@redhat.com>
 */

#pragma once

#if !defined (__SIT_DISPLAY_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/display.h> can be included directly."
#endif

#include <sit/display/sitdisplaytypes.h>

G_BEGIN_DECLS

#define SIT_TYPE_APP_LAUNCH_CONTEXT         (sit_app_launch_context_get_type ())
#define SIT_APP_LAUNCH_CONTEXT(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_APP_LAUNCH_CONTEXT, SitAppLaunchContext))
#define SIT_IS_APP_LAUNCH_CONTEXT(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_APP_LAUNCH_CONTEXT))


SIT_AVAILABLE_IN_ALL
GType                sit_app_launch_context_get_type      (void);

SIT_AVAILABLE_IN_ALL
SitDisplay *         sit_app_launch_context_get_display   (SitAppLaunchContext *context);

SIT_AVAILABLE_IN_ALL
void                 sit_app_launch_context_set_desktop   (SitAppLaunchContext *context,
                                                           int                  desktop);
SIT_AVAILABLE_IN_ALL
void                 sit_app_launch_context_set_timestamp (SitAppLaunchContext *context,
                                                           guint32              timestamp);
SIT_AVAILABLE_IN_ALL
void                 sit_app_launch_context_set_icon      (SitAppLaunchContext *context,
                                                           GIcon               *icon);
SIT_AVAILABLE_IN_ALL
void                 sit_app_launch_context_set_icon_name (SitAppLaunchContext *context,
                                                           const char          *icon_name);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitAppLaunchContext, g_object_unref)

G_END_DECLS

