/*
 * Copyright © 2011 Canonical Limited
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

#include <gio/gio.h>
#include "sitwidget.h"

G_BEGIN_DECLS

#define SIT_TYPE_ACTION_MUXER                               (sit_action_muxer_get_type ())
#define SIT_ACTION_MUXER(inst)                              (G_TYPE_CHECK_INSTANCE_CAST ((inst),                     \
                                                             SIT_TYPE_ACTION_MUXER, SitActionMuxer))
#define SIT_IS_ACTION_MUXER(inst)                           (G_TYPE_CHECK_INSTANCE_TYPE ((inst),                     \
                                                             SIT_TYPE_ACTION_MUXER))

typedef struct _SitWidgetAction SitWidgetAction;
typedef struct _SitActionMuxer SitActionMuxer;

struct _SitWidgetAction
{
  SitWidgetAction *next;

  char *name;
  GType owner;

  const GVariantType *parameter_type;
  SitWidgetActionActivateFunc activate;

  const GVariantType *state_type;
  GParamSpec *pspec;
};

GType                   sit_action_muxer_get_type                       (void);
SitActionMuxer *        sit_action_muxer_new                            (SitWidget      *widget);

void                    sit_action_muxer_insert                         (SitActionMuxer *muxer,
                                                                         const char     *prefix,
                                                                         GActionGroup   *action_group);

void                    sit_action_muxer_remove                         (SitActionMuxer *muxer,
                                                                         const char     *prefix);
GActionGroup *          sit_action_muxer_find                           (SitActionMuxer *muxer,
                                                                         const char     *action_name,
                                                                         const char    **unprefixed_name);
GActionGroup *          sit_action_muxer_get_group                      (SitActionMuxer *muxer,
                                                                         const char     *group_name);
SitActionMuxer *        sit_action_muxer_get_parent                     (SitActionMuxer *muxer);

void                    sit_action_muxer_set_parent                     (SitActionMuxer *muxer,
                                                                         SitActionMuxer *parent);

/* GActionGroup equivalent api */
gboolean                sit_action_muxer_query_action                   (SitActionMuxer      *muxer,
                                                                         const char          *action_name,
                                                                         gboolean            *enabled,
                                                                         const GVariantType **parameter_type,
                                                                         const GVariantType **state_type,
                                                                         GVariant           **state_hint,
                                                                         GVariant           **state) G_GNUC_WARN_UNUSED_RESULT;
void                    sit_action_muxer_activate_action                (SitActionMuxer      *muxer,
                                                                         const char          *action_name,
                                                                         GVariant            *parameter);
void                    sit_action_muxer_change_action_state            (SitActionMuxer      *muxer,
                                                                         const char          *action_name,
                                                                         GVariant            *state);
gboolean                sit_action_muxer_has_action                     (SitActionMuxer      *muxer,
                                                                         const char          *action_name);
char **                 sit_action_muxer_list_actions                   (SitActionMuxer      *muxer,
                                                                         gboolean             local_only);

/* api for class actions */
void                    sit_action_muxer_action_enabled_changed         (SitActionMuxer      *muxer,
                                                                         const char          *action_name,
                                                                         gboolean             enabled);
void                    sit_action_muxer_action_state_changed           (SitActionMuxer      *muxer,
                                                                         const char          *action_name,
                                                                         GVariant            *state);
void                    sit_action_muxer_connect_class_actions          (SitActionMuxer      *muxer);

/* api for accels */
void                    sit_action_muxer_set_primary_accel              (SitActionMuxer      *muxer,
                                                                         const char          *action_and_target,
                                                                         const char          *primary_accel);
const char *            sit_action_muxer_get_primary_accel              (SitActionMuxer      *muxer,
                                                                         const char          *action_and_target);

/* No better place for these... */
char *                  sit_print_action_and_target                     (const char          *action_namespace,
                                                                         const char          *action_name,
                                                                         GVariant            *target);
char *                  sit_normalise_detailed_action_name              (const char          *detailed_action_name);

G_END_DECLS

