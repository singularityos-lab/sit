/* GTK - The GIMP Toolkit
 * Copyright (C) 2012, One Laptop Per Child.
 * Copyright (C) 2014, Red Hat, Inc.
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

typedef struct _SitEventControllerClass SitEventControllerClass;

#include <sit/display.h>
#include <sit/sittypes.h>
#include <sit/sitenums.h>

G_BEGIN_DECLS

#define SIT_TYPE_EVENT_CONTROLLER         (sit_event_controller_get_type ())
#define SIT_EVENT_CONTROLLER(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_EVENT_CONTROLLER, SitEventController))
#define SIT_EVENT_CONTROLLER_CLASS(k)     (G_TYPE_CHECK_CLASS_CAST ((k), SIT_TYPE_EVENT_CONTROLLER, SitEventControllerClass))
#define SIT_IS_EVENT_CONTROLLER(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_EVENT_CONTROLLER))
#define SIT_IS_EVENT_CONTROLLER_CLASS(k)  (G_TYPE_CHECK_CLASS_TYPE ((k), SIT_TYPE_EVENT_CONTROLLER))
#define SIT_EVENT_CONTROLLER_GET_CLASS(o) (G_TYPE_INSTANCE_GET_CLASS ((o), SIT_TYPE_EVENT_CONTROLLER, SitEventControllerClass))



SIT_AVAILABLE_IN_ALL
GType        sit_event_controller_get_type       (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitWidget  * sit_event_controller_get_widget     (SitEventController *controller);

SIT_AVAILABLE_IN_ALL
void         sit_event_controller_reset          (SitEventController *controller);

SIT_AVAILABLE_IN_ALL
SitPropagationPhase sit_event_controller_get_propagation_phase (SitEventController *controller);

SIT_AVAILABLE_IN_ALL
void                sit_event_controller_set_propagation_phase (SitEventController  *controller,
                                                                SitPropagationPhase  phase);

SIT_AVAILABLE_IN_ALL
SitPropagationLimit sit_event_controller_get_propagation_limit (SitEventController *controller);

SIT_AVAILABLE_IN_ALL
void                sit_event_controller_set_propagation_limit (SitEventController  *controller,
                                                                SitPropagationLimit  limit);
SIT_AVAILABLE_IN_ALL
const char *        sit_event_controller_get_name              (SitEventController *controller);
SIT_AVAILABLE_IN_ALL
void                sit_event_controller_set_name              (SitEventController *controller,
                                                                const char         *name);
SIT_AVAILABLE_IN_4_8
void                sit_event_controller_set_static_name       (SitEventController *controller,
                                                                const char         *name);

SIT_AVAILABLE_IN_ALL
SitEvent *          sit_event_controller_get_current_event    (SitEventController *controller);
SIT_AVAILABLE_IN_ALL
guint32             sit_event_controller_get_current_event_time   (SitEventController *controller);
SIT_AVAILABLE_IN_ALL
SitDevice *         sit_event_controller_get_current_event_device (SitEventController *controller);
SIT_AVAILABLE_IN_ALL
SitModifierType     sit_event_controller_get_current_event_state (SitEventController *controller);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitEventController, g_object_unref)

G_END_DECLS

