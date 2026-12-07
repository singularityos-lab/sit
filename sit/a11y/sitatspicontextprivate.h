/* sitatspicontextprivate.h: AT-SPI SitATContext implementation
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

#include "sitatcontextprivate.h"
#include "sitatspiprivate.h"

G_BEGIN_DECLS

#define SIT_TYPE_AT_SPI_CONTEXT (sit_at_spi_context_get_type())

G_DECLARE_FINAL_TYPE (SitAtSpiContext, sit_at_spi_context, SIT, AT_SPI_CONTEXT, SitATContext)

SitATContext *
sit_at_spi_create_context (SitAccessibleRole  accessible_role,
                           SitAccessible     *accessible,
                           GdkDisplay        *display);

const char *
sit_at_spi_context_get_context_path (SitAtSpiContext *self);

GVariant *
sit_at_spi_context_to_ref (SitAtSpiContext *self);

SitAtSpiRoot *
sit_at_spi_context_get_root (SitAtSpiContext *self);

GVariant *
sit_at_spi_context_get_parent_ref (SitAtSpiContext *self);

GVariant *
sit_at_spi_context_get_interfaces (SitAtSpiContext *self);

GVariant *
sit_at_spi_context_get_states (SitAtSpiContext *self);

int
sit_at_spi_context_get_index_in_parent (SitAtSpiContext *self);

int
sit_at_spi_context_get_child_count (SitAtSpiContext *self);

G_END_DECLS
