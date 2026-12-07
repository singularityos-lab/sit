/*
 * Copyright © 2011, 2013 Canonical Limited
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
 * Author: Ryan Lortie <desrt@desrt.ca>
 */

#pragma once

#include "sitactionobservableprivate.h"

#define SIT_TYPE_MENU_TRACKER_ITEM                          (sit_menu_tracker_item_get_type ())
#define SIT_MENU_TRACKER_ITEM(inst)                         (G_TYPE_CHECK_INSTANCE_CAST ((inst), \
                                                             SIT_TYPE_MENU_TRACKER_ITEM, SitMenuTrackerItem))
#define SIT_IS_MENU_TRACKER_ITEM(inst)                      (G_TYPE_CHECK_INSTANCE_TYPE ((inst), \
                                                             SIT_TYPE_MENU_TRACKER_ITEM))

typedef struct _SitMenuTrackerItem SitMenuTrackerItem;

#define SIT_TYPE_MENU_TRACKER_ITEM_ROLE                     (sit_menu_tracker_item_role_get_type ())

typedef enum  {
  SIT_MENU_TRACKER_ITEM_ROLE_NORMAL,
  SIT_MENU_TRACKER_ITEM_ROLE_CHECK,
  SIT_MENU_TRACKER_ITEM_ROLE_RADIO,
} SitMenuTrackerItemRole;

GType                   sit_menu_tracker_item_get_type                  (void) G_GNUC_CONST;

GType                   sit_menu_tracker_item_role_get_type             (void) G_GNUC_CONST;

SitMenuTrackerItem *   _sit_menu_tracker_item_new                       (SitActionObservable *observable,
                                                                         GMenuModel          *model,
                                                                         int                  item_index,
                                                                         gboolean             mac_os_mode,
                                                                         const char          *action_namespace,
                                                                         gboolean             is_separator);

const char *           sit_menu_tracker_item_get_action_name           (SitMenuTrackerItem *self);

GVariant *             sit_menu_tracker_item_get_action_target         (SitMenuTrackerItem *self);

const char *           sit_menu_tracker_item_get_special               (SitMenuTrackerItem *self);

const char *           sit_menu_tracker_item_get_custom                (SitMenuTrackerItem *self);

const char *           sit_menu_tracker_item_get_display_hint          (SitMenuTrackerItem *self);

const char *           sit_menu_tracker_item_get_text_direction        (SitMenuTrackerItem *self);

SitActionObservable *  _sit_menu_tracker_item_get_observable            (SitMenuTrackerItem *self);

gboolean                sit_menu_tracker_item_get_is_separator          (SitMenuTrackerItem *self);

gboolean                sit_menu_tracker_item_get_has_link              (SitMenuTrackerItem *self,
                                                                         const char         *link_name);

const char *           sit_menu_tracker_item_get_label                 (SitMenuTrackerItem *self);

gboolean               sit_menu_tracker_item_get_use_markup            (SitMenuTrackerItem *self);

GIcon *                 sit_menu_tracker_item_get_icon                  (SitMenuTrackerItem *self);

GIcon *                 sit_menu_tracker_item_get_verb_icon             (SitMenuTrackerItem *self);

gboolean                sit_menu_tracker_item_get_sensitive             (SitMenuTrackerItem *self);

SitMenuTrackerItemRole  sit_menu_tracker_item_get_role                  (SitMenuTrackerItem *self);

gboolean                sit_menu_tracker_item_get_toggled               (SitMenuTrackerItem *self);

const char *           sit_menu_tracker_item_get_accel                 (SitMenuTrackerItem *self);

GMenuModel *           _sit_menu_tracker_item_get_link                  (SitMenuTrackerItem *self,
                                                                         const char         *link_name);

char *                _sit_menu_tracker_item_get_link_namespace        (SitMenuTrackerItem *self);

gboolean                sit_menu_tracker_item_may_disappear             (SitMenuTrackerItem *self);

gboolean                sit_menu_tracker_item_get_is_visible            (SitMenuTrackerItem *self);

gboolean                sit_menu_tracker_item_get_should_request_show   (SitMenuTrackerItem *self);

void                    sit_menu_tracker_item_activated                 (SitMenuTrackerItem *self);

void                    sit_menu_tracker_item_request_submenu_shown     (SitMenuTrackerItem *self,
                                                                         gboolean            shown);

gboolean                sit_menu_tracker_item_get_submenu_shown         (SitMenuTrackerItem *self);

