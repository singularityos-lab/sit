/* sitaccesskitrootprivate.h: AccessKit root object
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

#include "sitaccesskitcontextprivate.h"
#include "sitroot.h"

#include <accesskit.h>

G_BEGIN_DECLS

#define SIT_TYPE_ACCESSKIT_ROOT (sit_accesskit_root_get_type())

G_DECLARE_FINAL_TYPE (SitAccessKitRoot, sit_accesskit_root, SIT, ACCESSKIT_ROOT, GObject)

SitAccessKitRoot *
sit_accesskit_root_new (SitRoot *root_widget);

guint32
sit_accesskit_root_new_id (SitAccessKitRoot *self);

guint32
sit_accesskit_root_add_context (SitAccessKitRoot    *self,
                                SitAccessKitContext *context);

void
sit_accesskit_root_remove_context (SitAccessKitRoot *self, guint32 id);

void
sit_accesskit_root_queue_update (SitAccessKitRoot *self,
                                 guint32           id,
                                 gboolean          force_to_end);

void
sit_accesskit_root_update_tree (SitAccessKitRoot *self);

void
sit_accesskit_root_update_window_focus_state (SitAccessKitRoot *self,
                                              gboolean          focused);

G_END_DECLS
