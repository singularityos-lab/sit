/*
 * Copyright © 2020 Red Hat, Inc.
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
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Authors: Matthias Clasen <mclasen@redhat.com>
 */

#pragma once

#if !defined (__SIT_DISPLAY_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/display.h> can be included directly."
#endif

#include <sit/display/sitpopuplayout.h>
#include <sit/display/sitsurface.h>

G_BEGIN_DECLS

#define SIT_TYPE_POPUP (sit_popup_get_type ())

SIT_AVAILABLE_IN_ALL
G_DECLARE_INTERFACE (SitPopup, sit_popup, SIT, POPUP, GObject)

SIT_AVAILABLE_IN_ALL
gboolean        sit_popup_present               (SitPopup       *popup,
                                                 int             width,
                                                 int             height,
                                                 SitPopupLayout *layout);

SIT_AVAILABLE_IN_ALL
SitGravity      sit_popup_get_surface_anchor    (SitPopup       *popup);

SIT_AVAILABLE_IN_ALL
SitGravity      sit_popup_get_rect_anchor       (SitPopup       *popup);

SIT_AVAILABLE_IN_ALL
SitSurface *    sit_popup_get_parent            (SitPopup       *popup);

SIT_AVAILABLE_IN_ALL
int             sit_popup_get_position_x        (SitPopup       *popup);

SIT_AVAILABLE_IN_ALL
int             sit_popup_get_position_y        (SitPopup       *popup);

SIT_AVAILABLE_IN_ALL
gboolean        sit_popup_get_autohide          (SitPopup       *popup);

G_END_DECLS

