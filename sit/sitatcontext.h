/* sitatcontext.h: Assistive technology context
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

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sittypes.h>
#include <sit/sitenums.h>
#include <sit/sitaccessible.h>

G_BEGIN_DECLS

#define SIT_TYPE_AT_CONTEXT (sit_at_context_get_type())

SIT_AVAILABLE_IN_ALL
SIT_DECLARE_INTERNAL_TYPE (SitATContext, sit_at_context, SIT, AT_CONTEXT, GObject)

SIT_AVAILABLE_IN_ALL
SitAccessible *         sit_at_context_get_accessible           (SitATContext      *self);
SIT_AVAILABLE_IN_ALL
SitAccessibleRole       sit_at_context_get_accessible_role      (SitATContext      *self);

SIT_AVAILABLE_IN_ALL
SitATContext *          sit_at_context_create                   (SitAccessibleRole  accessible_role,
                                                                 SitAccessible     *accessible,
                                                                 SitDisplay        *display);

G_END_DECLS
