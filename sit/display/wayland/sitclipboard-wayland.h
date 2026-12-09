/* SIT - The GIMP Drawing Kit
 * Copyright (C) 2017 Red Hat, Inc.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#include "sit/display/sitclipboard.h"

#include <wayland-client.h>

G_BEGIN_DECLS

#define SIT_TYPE_WAYLAND_CLIPBOARD    (sit_wayland_clipboard_get_type ())
#define SIT_WAYLAND_CLIPBOARD(obj)    (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_WAYLAND_CLIPBOARD, SitWaylandClipboard))
#define SIT_IS_WAYLAND_CLIPBOARD(obj) (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_WAYLAND_CLIPBOARD))

typedef struct _SitWaylandClipboard SitWaylandClipboard;

GType                   sit_wayland_clipboard_get_type              (void) G_GNUC_CONST;

SitClipboard *          sit_wayland_clipboard_new                   (SitDisplay             *display);

void                    sit_wayland_clipboard_claim_remote          (SitWaylandClipboard    *cb,
                                                                     struct wl_data_offer   *offer,
                                                                     SitContentFormats      *formats);

G_END_DECLS

