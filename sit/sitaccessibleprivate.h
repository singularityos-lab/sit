/* sitaccessibleprivate.h: Accessible interface
 *
 * Copyright 2020  GNOME Foundation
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

#include "sitaccessible.h"

G_BEGIN_DECLS

/* < private >
 * SitAccessiblePlatformChange:
 * @SIT_ACCESSIBLE_PLATFORM_CHANGE_FOCUSABLE: whether the accessible has changed
 *   its focusable state
 * @SIT_ACCESSIBLE_PLATFORM_CHANGE_FOCUSED: whether the accessible has changed its
 *   focused state
 * @SIT_ACCESSIBLE_PLATFORM_CHANGE_ACTIVE: whether the accessible has changed its
 *   active state
 *
 * Represents the various platform changes which can occur and are communicated
 * using [method@Sit.Accessible.platform_changed].
 */
typedef enum {
  SIT_ACCESSIBLE_PLATFORM_CHANGE_FOCUSABLE = 1 << SIT_ACCESSIBLE_PLATFORM_STATE_FOCUSABLE,
  SIT_ACCESSIBLE_PLATFORM_CHANGE_FOCUSED   = 1 << SIT_ACCESSIBLE_PLATFORM_STATE_FOCUSED,
  SIT_ACCESSIBLE_PLATFORM_CHANGE_ACTIVE    = 1 << SIT_ACCESSIBLE_PLATFORM_STATE_ACTIVE,
} SitAccessiblePlatformChange;

typedef enum {
  SIT_ACCESSIBLE_CHILD_STATE_ADDED,
  SIT_ACCESSIBLE_CHILD_STATE_REMOVED
} SitAccessibleChildState;

typedef enum {
  SIT_ACCESSIBLE_CHILD_CHANGE_ADDED   = 1 << SIT_ACCESSIBLE_CHILD_STATE_ADDED,
  SIT_ACCESSIBLE_CHILD_CHANGE_REMOVED = 1 << SIT_ACCESSIBLE_CHILD_STATE_REMOVED
} SitAccessibleChildChange;

const char *    sit_accessible_role_to_name     (SitAccessibleRole  role,
                                                 const char        *domain);

gboolean        sit_accessible_role_is_range_subclass (SitAccessibleRole role);

gboolean        sit_accessible_role_is_subclass       (SitAccessibleRole role,
                                                       SitAccessibleRole superclass);

gboolean        sit_accessible_role_is_abstract       (SitAccessibleRole role);

/* < private >
 * SitAccessibleNaming:
 * @SIT_ACCESSIBLE_NAME_ALLOWED:
 *   The role allows an accessible name and description
 * @SIT_ACCESSIBLE_NAME_PROHIBITED:
 *   The role does not allow an accessible name and description
 * @SIT_ACCESSIBLE_NAME_REQUIRED:
 *   The role requires an accessible name and description
 * @SIT_ACCESSIBLE_NAME_RECOMMENDED:
 *   It is recommended to set the label property or labelled-by relation
 *   for this role
 * @SIT_ACCESSIBLE_NAME_NOT_RECOMMENDED:
 *   It is recommended not to set the label property or labelled-by relation
 *   for this role
 *
 * Information about naming requirements for accessible roles.
 */
typedef enum {
  SIT_ACCESSIBLE_NAME_ALLOWED,
  SIT_ACCESSIBLE_NAME_PROHIBITED,
  SIT_ACCESSIBLE_NAME_REQUIRED,
  SIT_ACCESSIBLE_NAME_RECOMMENDED,
  SIT_ACCESSIBLE_NAME_NOT_RECOMMENDED,
} SitAccessibleNaming;

gboolean sit_accessible_role_supports_name_from_author  (SitAccessibleRole role) G_GNUC_CONST;
gboolean sit_accessible_role_supports_name_from_content (SitAccessibleRole role) G_GNUC_CONST;
SitAccessibleNaming sit_accessible_role_get_naming      (SitAccessibleRole role) G_GNUC_CONST;

gboolean        sit_accessible_should_present   (SitAccessible     *self);

void            sit_accessible_update_children  (SitAccessible           *self,
                                                 SitAccessible           *child,
                                                 SitAccessibleChildState  state);

void            sit_accessible_bounds_changed   (SitAccessible *self);

gboolean        sit_accessible_is_password_text (SitAccessible *accessible);

G_END_DECLS
