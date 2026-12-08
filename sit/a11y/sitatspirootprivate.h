/* sitatspirootprivate.h: AT-SPI root object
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

#include <gio/gio.h>

#include "sitatcontextprivate.h"
#include "sitatspiprivate.h"

G_BEGIN_DECLS

#define SIT_TYPE_AT_SPI_ROOT (sit_at_spi_root_get_type())

G_DECLARE_FINAL_TYPE (SitAtSpiRoot, sit_at_spi_root, SIT, AT_SPI_ROOT, GObject)

SitAtSpiRoot *
sit_at_spi_root_new (const char *bus_address);

typedef void (* SitAtSpiRootRegisterFunc) (SitAtSpiRoot *root,
                                           SitAtSpiContext *context);

void
sit_at_spi_root_queue_register (SitAtSpiRoot *self,
                                SitAtSpiContext *context,
                                SitAtSpiRootRegisterFunc func);

void
sit_at_spi_root_unregister (SitAtSpiRoot *self,
                            SitAtSpiContext *context);

GDBusConnection *
sit_at_spi_root_get_connection (SitAtSpiRoot *self);

SitAtSpiCache *
sit_at_spi_root_get_cache (SitAtSpiRoot *self);

const char *
sit_at_spi_root_get_base_path (SitAtSpiRoot *self);

GVariant *
sit_at_spi_root_to_ref (SitAtSpiRoot *self);

void
sit_at_spi_root_child_changed (SitAtSpiRoot             *self,
                               SitAccessibleChildChange  change,
                               SitAccessible            *child);

gboolean
sit_at_spi_root_has_event_listeners (SitAtSpiRoot *self);

G_END_DECLS
