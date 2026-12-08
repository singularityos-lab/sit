/*
 * Copyright © 2025 Red Hat, Inc
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#include "sitdevice.h"
#include "sitdrag.h"
#include "sitdisplaydrop.h"
#include "sitcontentformats.h"

#include <wayland-client.h>

/* the magic mime type we use for local DND operations.
 * We offer it to every dnd operation, but will strip it out on the drop
 * site unless we can prove it's a local DND - then we will use only
 * this type
 */
#define SIT_WAYLAND_LOCAL_DND_MIME_TYPE "application/x-sit-local-dnd"

SitDropOperation *        sit_wayland_drop_new                      (SitDevice             *device,
                                                            SitDragOperation               *drag,
                                                            SitContentFormats     *formats,
                                                            SitSurface            *surface,
                                                            struct wl_data_offer  *offer,
                                                            uint32_t               serial);
void             sit_wayland_drop_set_source_actions       (SitDropOperation               *drop,
                                                            uint32_t               source_actions);
void             sit_wayland_drop_set_action               (SitDropOperation               *drop,
                                                            uint32_t               action);
