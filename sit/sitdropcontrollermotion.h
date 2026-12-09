/*
 * Copyright © 2020 Benjamin Otte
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

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/display.h>
#include <sit/siteventcontroller.h>

G_BEGIN_DECLS

#define SIT_TYPE_DROP_CONTROLLER_MOTION         (sit_drop_controller_motion_get_type ())
#define SIT_DROP_CONTROLLER_MOTION(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_DROP_CONTROLLER_MOTION, SitDropControllerMotion))
#define SIT_DROP_CONTROLLER_MOTION_CLASS(k)     (G_TYPE_CHECK_CLASS_CAST ((k), SIT_TYPE_DROP_CONTROLLER_MOTION, SitDropControllerMotionClass))
#define SIT_IS_DROP_CONTROLLER_MOTION(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_DROP_CONTROLLER_MOTION))
#define SIT_IS_DROP_CONTROLLER_MOTION_CLASS(k)  (G_TYPE_CHECK_CLASS_TYPE ((k), SIT_TYPE_DROP_CONTROLLER_MOTION))
#define SIT_DROP_CONTROLLER_MOTION_GET_CLASS(o) (G_TYPE_INSTANCE_GET_CLASS ((o), SIT_TYPE_DROP_CONTROLLER_MOTION, SitDropControllerMotionClass))

typedef struct _SitDropControllerMotion SitDropControllerMotion;
typedef struct _SitDropControllerMotionClass SitDropControllerMotionClass;

SIT_AVAILABLE_IN_ALL
GType                   sit_drop_controller_motion_get_type             (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitEventController *    sit_drop_controller_motion_new                  (void);

SIT_AVAILABLE_IN_ALL
gboolean                sit_drop_controller_motion_contains_pointer     (SitDropControllerMotion        *self);
SIT_AVAILABLE_IN_ALL
SitDropOperation *               sit_drop_controller_motion_get_drop             (SitDropControllerMotion        *self);
SIT_AVAILABLE_IN_ALL
gboolean                sit_drop_controller_motion_is_pointer           (SitDropControllerMotion        *self);

G_END_DECLS

