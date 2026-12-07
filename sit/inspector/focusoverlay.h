/*
 * Copyright © 2018 Benjamin Otte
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
 * Authors: Benjamin Otte <otte@gnome.org>
 */

#pragma once

#include "inspectoroverlay.h"

G_BEGIN_DECLS

#define SIT_TYPE_FOCUS_OVERLAY             (sit_focus_overlay_get_type ())
G_DECLARE_FINAL_TYPE (SitFocusOverlay, sit_focus_overlay, SIT, FOCUS_OVERLAY, SitInspectorOverlay)

SitInspectorOverlay *   sit_focus_overlay_new               (void);
void                    sit_focus_overlay_set_color         (SitFocusOverlay    *self,
                                                             const GdkRGBA      *color);

G_END_DECLS

