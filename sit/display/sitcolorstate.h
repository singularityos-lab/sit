/* sitcolorstate.h
 *
 * Copyright 2024 Red Hat, Inc.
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

#if !defined (__SIT_DISPLAY_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/display.h> can be included directly."
#endif

#include <sit/display/sitdisplaytypes.h>

G_BEGIN_DECLS

#define SIT_TYPE_COLOR_STATE (sit_color_state_get_type ())

SIT_AVAILABLE_IN_4_16
GType           sit_color_state_get_type                (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_4_16
SitColorState * sit_color_state_ref                     (SitColorState  *self);

SIT_AVAILABLE_IN_4_16
void            sit_color_state_unref                   (SitColorState  *self);

SIT_AVAILABLE_IN_4_16
SitColorState * sit_color_state_get_srgb                (void);

SIT_AVAILABLE_IN_4_16
SitColorState * sit_color_state_get_srgb_linear         (void);

SIT_AVAILABLE_IN_4_16
SitColorState * sit_color_state_get_rec2100_pq          (void);

SIT_AVAILABLE_IN_4_16
SitColorState * sit_color_state_get_rec2100_linear      (void);

SIT_AVAILABLE_IN_4_16
SitColorState * sit_color_state_get_oklab               (void);

SIT_AVAILABLE_IN_4_16
SitColorState * sit_color_state_get_oklch               (void);

SIT_AVAILABLE_IN_4_16
gboolean        sit_color_state_equal                   (SitColorState  *self,
                                                         SitColorState  *other);

SIT_AVAILABLE_IN_4_20
gboolean        sit_color_state_equivalent              (SitColorState  *self,
                                                         SitColorState  *other);

SIT_AVAILABLE_IN_4_16
SitCicpParams  *sit_color_state_create_cicp_params      (SitColorState  *self);


G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitColorState, sit_color_state_unref)

G_END_DECLS
