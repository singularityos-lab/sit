/*
 * Copyright © 2012 Canonical Limited
 *
 * This library is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as
 * published by the Free Software Foundation; either version 2 of the
 * licence or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Authors: Ryan Lortie <desrt@desrt.ca>
 */

#pragma once

#include <sit/sitapplication.h>
#include <sit/sitactionable.h>
#include <sit/sitmodelbuttonprivate.h>

#define SIT_TYPE_ACTION_HELPER                              (sit_action_helper_get_type ())
#define SIT_ACTION_HELPER(inst)                             (G_TYPE_CHECK_INSTANCE_CAST ((inst),                      \
                                                             SIT_TYPE_ACTION_HELPER, SitActionHelper))
#define SIT_IS_ACTION_HELPER(inst)                          (G_TYPE_CHECK_INSTANCE_TYPE ((inst),                      \
                                                             SIT_TYPE_ACTION_HELPER))

typedef struct _SitActionHelper                             SitActionHelper;

GType                   sit_action_helper_get_type                      (void);

SitActionHelper *       sit_action_helper_new                           (SitActionable   *widget);

void                    sit_action_helper_set_action_name               (SitActionHelper *helper,
                                                                         const char      *action_name);
void                    sit_action_helper_set_action_target_value       (SitActionHelper *helper,
                                                                         GVariant        *action_target);
const char *           sit_action_helper_get_action_name               (SitActionHelper *helper);
GVariant *              sit_action_helper_get_action_target_value       (SitActionHelper *helper);

gboolean                sit_action_helper_get_enabled                   (SitActionHelper *helper);
gboolean                sit_action_helper_get_active                    (SitActionHelper *helper);

void                    sit_action_helper_activate                      (SitActionHelper *helper);

SitButtonRole           sit_action_helper_get_role                      (SitActionHelper *helper);


