/* GTK - The GIMP Toolkit
 * Copyright (C) 2020, Red Hat, Inc.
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
 * Author(s): Matthias Clasen <mclasen@redhat.com>
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/display.h>
#include <sit/siteventcontroller.h>
#include <sit/sitimcontext.h>

G_BEGIN_DECLS

#define SIT_TYPE_EVENT_CONTROLLER_FOCUS         (sit_event_controller_focus_get_type ())
#define SIT_EVENT_CONTROLLER_FOCUS(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_EVENT_CONTROLLER_FOCUS, SitEventControllerFocus))
#define SIT_EVENT_CONTROLLER_FOCUS_CLASS(k)     (G_TYPE_CHECK_CLASS_CAST ((k), SIT_TYPE_EVENT_CONTROLLER_FOCUS, SitEventControllerFocusClass))
#define SIT_IS_EVENT_CONTROLLER_FOCUS(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_EVENT_CONTROLLER_FOCUS))
#define SIT_IS_EVENT_CONTROLLER_FOCUS_CLASS(k)  (G_TYPE_CHECK_CLASS_TYPE ((k), SIT_TYPE_EVENT_CONTROLLER_FOCUS))
#define SIT_EVENT_CONTROLLER_FOCUS_GET_CLASS(o) (G_TYPE_INSTANCE_GET_CLASS ((o), SIT_TYPE_EVENT_CONTROLLER_FOCUS, SitEventControllerFocusClass))

typedef struct _SitEventControllerFocus SitEventControllerFocus;
typedef struct _SitEventControllerFocusClass SitEventControllerFocusClass;

SIT_AVAILABLE_IN_ALL
GType               sit_event_controller_focus_get_type  (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitEventController *sit_event_controller_focus_new (void);

SIT_AVAILABLE_IN_ALL
gboolean            sit_event_controller_focus_contains_focus     (SitEventControllerFocus  *self);
SIT_AVAILABLE_IN_ALL
gboolean            sit_event_controller_focus_is_focus           (SitEventControllerFocus  *self);


G_END_DECLS

