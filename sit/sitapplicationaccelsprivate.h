/*
 * Copyright © 2013 Canonical Limited
 * Copyright © 2016 Sébastien Wilmet
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the licence, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Authors: Ryan Lortie <desrt@desrt.ca>
 *          Sébastien Wilmet <swilmet@gnome.org>
 */

#pragma once

#include <gio/gio.h>
#include "sitwindowprivate.h"

G_BEGIN_DECLS

#define SIT_TYPE_APPLICATION_ACCELS (sit_application_accels_get_type ())
G_DECLARE_FINAL_TYPE (SitApplicationAccels, sit_application_accels,
                      SIT, APPLICATION_ACCELS,
                      GObject)

SitApplicationAccels *
                sit_application_accels_new                          (void);

void            sit_application_accels_set_accels_for_action        (SitApplicationAccels *accels,
                                                                     const char           *detailed_action_name,
                                                                     const char * const  *accelerators);

char **        sit_application_accels_get_accels_for_action        (SitApplicationAccels *accels,
                                                                     const char           *detailed_action_name);

char **        sit_application_accels_get_actions_for_accel        (SitApplicationAccels *accels,
                                                                     const char           *accel);

char **        sit_application_accels_list_action_descriptions     (SitApplicationAccels *accels);

GListModel *    sit_application_accels_get_shortcuts                (SitApplicationAccels *accels);

G_END_DECLS

