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

#include <glib-object.h>
#include <sit/display.h>

G_BEGIN_DECLS

#define SIT_TYPE_ACTIONABLE                                 (sit_actionable_get_type ())
#define SIT_ACTIONABLE(inst)                                (G_TYPE_CHECK_INSTANCE_CAST ((inst),                     \
                                                             SIT_TYPE_ACTIONABLE, SitActionable))
#define SIT_IS_ACTIONABLE(inst)                             (G_TYPE_CHECK_INSTANCE_TYPE ((inst),                     \
                                                             SIT_TYPE_ACTIONABLE))
#define SIT_ACTIONABLE_GET_IFACE(inst)                      (G_TYPE_INSTANCE_GET_INTERFACE ((inst),                  \
                                                             SIT_TYPE_ACTIONABLE, SitActionableInterface))

typedef struct _SitActionableInterface                      SitActionableInterface;
typedef struct _SitActionable                               SitActionable;

struct _SitActionableInterface
{
  /*< private >*/
  GTypeInterface g_iface;

  /*< public >*/

  const char * (* get_action_name)             (SitActionable *actionable);
  void          (* set_action_name)             (SitActionable *actionable,
                                                 const char    *action_name);
  GVariant *    (* get_action_target_value)     (SitActionable *actionable);
  void          (* set_action_target_value)     (SitActionable *actionable,
                                                 GVariant      *target_value);
};

SIT_AVAILABLE_IN_ALL
GType                   sit_actionable_get_type                         (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
const char *            sit_actionable_get_action_name                  (SitActionable *actionable);
SIT_AVAILABLE_IN_ALL
void                    sit_actionable_set_action_name                  (SitActionable *actionable,
                                                                         const char    *action_name);

SIT_AVAILABLE_IN_ALL
GVariant *              sit_actionable_get_action_target_value          (SitActionable *actionable);
SIT_AVAILABLE_IN_ALL
void                    sit_actionable_set_action_target_value          (SitActionable *actionable,
                                                                         GVariant      *target_value);

SIT_AVAILABLE_IN_ALL
void                    sit_actionable_set_action_target                (SitActionable *actionable,
                                                                         const char    *format_string,
                                                                         ...);

SIT_AVAILABLE_IN_ALL
void                    sit_actionable_set_detailed_action_name         (SitActionable *actionable,
                                                                         const char    *detailed_action_name);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitActionable, g_object_unref)

G_END_DECLS

