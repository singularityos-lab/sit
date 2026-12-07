/*
 * Copyright © 2013 Canonical Limited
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
 * License along with this library; if not, see <http://www.gnu.org/licenses/>.
 *
 * Author: Ryan Lortie <desrt@desrt.ca>
 */

#pragma once

#include "sitmenutrackeritemprivate.h"

typedef struct _SitMenuTracker SitMenuTracker;

typedef void         (* SitMenuTrackerInsertFunc)                       (SitMenuTrackerItem       *item,
                                                                         int                       position,
                                                                         gpointer                  user_data);

typedef void         (* SitMenuTrackerRemoveFunc)                       (int                       position,
                                                                         gpointer                  user_data);


SitMenuTracker *        sit_menu_tracker_new                            (SitActionObservable      *observer,
                                                                         GMenuModel               *model,
                                                                         gboolean                  with_separators,
                                                                         gboolean                  merge_sections,
                                                                         gboolean                  mac_os_mode,
                                                                         const char               *action_namespace,
                                                                         SitMenuTrackerInsertFunc  insert_func,
                                                                         SitMenuTrackerRemoveFunc  remove_func,
                                                                         gpointer                  user_data);

SitMenuTracker *        sit_menu_tracker_new_for_item_link              (SitMenuTrackerItem       *item,
                                                                         const char               *link_name,
                                                                         gboolean                  merge_sections,
                                                                         gboolean                  mac_os_mode,
                                                                         SitMenuTrackerInsertFunc  insert_func,
                                                                         SitMenuTrackerRemoveFunc  remove_func,
                                                                         gpointer                  user_data);

void                    sit_menu_tracker_free                           (SitMenuTracker           *tracker);

