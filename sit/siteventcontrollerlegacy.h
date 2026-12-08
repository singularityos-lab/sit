/* GTK - The GIMP Toolkit
 * Copyright (C) 2017, Red Hat, Inc.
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
 * Author(s): Carlos Garnacho <carlosg@gnome.org>
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/siteventcontroller.h>

G_BEGIN_DECLS

#define SIT_TYPE_EVENT_CONTROLLER_LEGACY         (sit_event_controller_legacy_get_type ())
#define SIT_EVENT_CONTROLLER_LEGACY(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_EVENT_CONTROLLER_LEGACY, SitEventControllerLegacy))
#define SIT_EVENT_CONTROLLER_LEGACY_CLASS(k)     (G_TYPE_CHECK_CLASS_CAST ((k), SIT_TYPE_EVENT_CONTROLLER_LEGACY, SitEventControllerLegacyClass))
#define SIT_IS_EVENT_CONTROLLER_LEGACY(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_EVENT_CONTROLLER_LEGACY))
#define SIT_IS_EVENT_CONTROLLER_LEGACY_CLASS(k)  (G_TYPE_CHECK_CLASS_TYPE ((k), SIT_TYPE_EVENT_CONTROLLER_LEGACY))
#define SIT_EVENT_CONTROLLER_LEGACY_GET_CLASS(o) (G_TYPE_INSTANCE_GET_CLASS ((o), SIT_TYPE_EVENT_CONTROLLER_LEGACY, SitEventControllerLegacyClass))

typedef struct _SitEventControllerLegacy SitEventControllerLegacy;
typedef struct _SitEventControllerLegacyClass SitEventControllerLegacyClass;

SIT_AVAILABLE_IN_ALL
GType               sit_event_controller_legacy_get_type   (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitEventController *sit_event_controller_legacy_new        (void);

G_END_DECLS

