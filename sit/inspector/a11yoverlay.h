/*
 * Copyright © 2023 Red Hat, Inc.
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

#include "inspectoroverlay.h"

G_BEGIN_DECLS

#define SIT_TYPE_A11Y_OVERLAY             (sit_a11y_overlay_get_type ())
G_DECLARE_FINAL_TYPE (SitA11yOverlay, sit_a11y_overlay, SIT, A11Y_OVERLAY, SitInspectorOverlay)

SitInspectorOverlay *   sit_a11y_overlay_new               (void);

G_END_DECLS

