/* sitatspitextprivate.h: AT-SPI Text implementation
 *
 * Copyright 2020 Red Hat, Inc.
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
#include "sitaccessible.h"

G_BEGIN_DECLS

const GDBusInterfaceVTable *sit_atspi_get_text_vtable (SitAccessible *accessible);

typedef void (SitAtspiTextChangedCallback) (gpointer    data,
                                            const char *kind,
                                            int         start,
                                            int         end,
                                            const char *text);
typedef void (SitAtspiTextSelectionCallback) (gpointer    data,
                                              const char *kind,
                                              int         position);

void sit_atspi_connect_text_signals    (SitAccessible *accessible,
                                        SitAtspiTextChangedCallback text_changed,
                                        SitAtspiTextSelectionCallback selection_changed,
                                        gpointer   data);
void sit_atspi_disconnect_text_signals (SitAccessible *accessible);

G_END_DECLS
