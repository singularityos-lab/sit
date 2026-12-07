/*
 * Copyright © 2011 Canonical Limited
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

#include <gio/gio.h>

G_BEGIN_DECLS

#define SIT_TYPE_ACTION_OBSERVER                            (sit_action_observer_get_type ())
#define SIT_ACTION_OBSERVER(inst)                           (G_TYPE_CHECK_INSTANCE_CAST ((inst),                     \
                                                             SIT_TYPE_ACTION_OBSERVER, SitActionObserver))
#define SIT_IS_ACTION_OBSERVER(inst)                        (G_TYPE_CHECK_INSTANCE_TYPE ((inst),                     \
                                                             SIT_TYPE_ACTION_OBSERVER))
#define SIT_ACTION_OBSERVER_GET_IFACE(inst)                 (G_TYPE_INSTANCE_GET_INTERFACE ((inst),                  \
                                                             SIT_TYPE_ACTION_OBSERVER, SitActionObserverInterface))

typedef struct _SitActionObserverInterface                  SitActionObserverInterface;
typedef struct _SitActionObservable                         SitActionObservable;
typedef struct _SitActionObserver                           SitActionObserver;

struct _SitActionObserverInterface
{
  GTypeInterface g_iface;

  void (* action_added)           (SitActionObserver    *observer,
                                   SitActionObservable  *observable,
                                   const char           *action_name,
                                   const GVariantType   *parameter_type,
                                   gboolean              enabled,
                                   GVariant             *state);
  void (* action_enabled_changed) (SitActionObserver    *observer,
                                   SitActionObservable  *observable,
                                   const char           *action_name,
                                   gboolean              enabled);
  void (* action_state_changed)   (SitActionObserver    *observer,
                                   SitActionObservable  *observable,
                                   const char           *action_name,
                                   GVariant             *state);
  void (* action_removed)         (SitActionObserver    *observer,
                                   SitActionObservable  *observable,
                                   const char           *action_name);
  void (* primary_accel_changed)  (SitActionObserver    *observer,
                                   SitActionObservable  *observable,
                                   const char           *action_name,
                                   const char           *action_and_target);
};

GType                   sit_action_observer_get_type                    (void);
void                    sit_action_observer_action_added                (SitActionObserver   *observer,
                                                                         SitActionObservable *observable,
                                                                         const char          *action_name,
                                                                         const GVariantType  *parameter_type,
                                                                         gboolean             enabled,
                                                                         GVariant            *state);
void                    sit_action_observer_action_enabled_changed      (SitActionObserver   *observer,
                                                                         SitActionObservable *observable,
                                                                         const char          *action_name,
                                                                         gboolean             enabled);
void                    sit_action_observer_action_state_changed        (SitActionObserver   *observer,
                                                                         SitActionObservable *observable,
                                                                         const char          *action_name,
                                                                         GVariant            *state);
void                    sit_action_observer_action_removed              (SitActionObserver   *observer,
                                                                         SitActionObservable *observable,
                                                                         const char          *action_name);
void                    sit_action_observer_primary_accel_changed       (SitActionObserver   *observer,
                                                                         SitActionObservable *observable,
                                                                         const char          *action_name,
                                                                         const char          *action_and_target);

G_END_DECLS

