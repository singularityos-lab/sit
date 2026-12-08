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

#include "sitactionobserverprivate.h"

G_BEGIN_DECLS

#define SIT_TYPE_ACTION_OBSERVABLE                          (sit_action_observable_get_type ())
#define SIT_ACTION_OBSERVABLE(inst)                         (G_TYPE_CHECK_INSTANCE_CAST ((inst),                     \
                                                             SIT_TYPE_ACTION_OBSERVABLE, SitActionObservable))
#define SIT_IS_ACTION_OBSERVABLE(inst)                      (G_TYPE_CHECK_INSTANCE_TYPE ((inst),                     \
                                                             SIT_TYPE_ACTION_OBSERVABLE))
#define SIT_ACTION_OBSERVABLE_GET_IFACE(inst)               (G_TYPE_INSTANCE_GET_INTERFACE ((inst),                  \
                                                             SIT_TYPE_ACTION_OBSERVABLE,                             \
                                                             SitActionObservableInterface))

typedef struct _SitActionObservableInterface                SitActionObservableInterface;

struct _SitActionObservableInterface
{
  GTypeInterface g_iface;

  void (* register_observer)   (SitActionObservable *observable,
                                const char          *action_name,
                                SitActionObserver   *observer);
  void (* unregister_observer) (SitActionObservable *observable,
                                const char          *action_name,
                                SitActionObserver   *observer);
};

GType                   sit_action_observable_get_type                  (void);
void                    sit_action_observable_register_observer         (SitActionObservable *observable,
                                                                         const char          *action_name,
                                                                         SitActionObserver   *observer);
void                    sit_action_observable_unregister_observer       (SitActionObservable *observable,
                                                                         const char          *action_name,
                                                                         SitActionObserver   *observer);

G_END_DECLS

