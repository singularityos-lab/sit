/* sittestatcontextprivate.h: Private test AT context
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

#include "sittestatcontext.h"
#include "sitatcontextprivate.h"

G_BEGIN_DECLS

#define SIT_TYPE_TEST_AT_CONTEXT (sit_test_at_context_get_type())

G_DECLARE_FINAL_TYPE (SitTestATContext, sit_test_at_context, SIT, TEST_AT_CONTEXT, SitATContext)

SitATContext *
sit_test_at_context_new (SitAccessibleRole  accessible_role,
                         SitAccessible     *accessible,
                         SitDisplay        *display);

G_END_DECLS
