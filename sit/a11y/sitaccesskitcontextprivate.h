/* sitaccesskitcontextprivate.h: AccessKit SitATContext implementation
 *
 * Copyright 2024  GNOME Foundation
 *
 * SPDX-License-Identifier: LGPL-2.1-or-later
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
 * License along with this library; if not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#include "sitatcontextprivate.h"

#include <accesskit.h>

G_BEGIN_DECLS

#define SIT_TYPE_ACCESSKIT_CONTEXT (sit_accesskit_context_get_type())

G_DECLARE_FINAL_TYPE (SitAccessKitContext, sit_accesskit_context, SIT, ACCESSKIT_CONTEXT, SitATContext)

SitATContext *
sit_accesskit_create_context (SitAccessibleRole  accessible_role,
                              SitAccessible     *accessible,
                              SitDisplay        *display);

guint32
sit_accesskit_context_get_id (SitAccessKitContext *self);

void
sit_accesskit_context_add_to_update (SitAccessKitContext   *self,
                                     accesskit_tree_update *update);

void
sit_accesskit_context_update_tree (SitAccessKitContext *self);

void
sit_accesskit_context_do_action (SitAccessKitContext            *self,
                                 const accesskit_action_request *request);

G_END_DECLS
