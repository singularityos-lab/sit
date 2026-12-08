/*
 * Copyright © 2019 Red Hat, Inc.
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

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/display.h>
#include <sit/sitwidget.h>

G_BEGIN_DECLS

#define SIT_TYPE_NATIVE               (sit_native_get_type ())

SIT_AVAILABLE_IN_ALL
G_DECLARE_INTERFACE (SitNative, sit_native, SIT, NATIVE, SitWidget)

SIT_AVAILABLE_IN_ALL
void        sit_native_realize         (SitNative *self);

SIT_AVAILABLE_IN_ALL
void        sit_native_unrealize       (SitNative *self);

SIT_AVAILABLE_IN_ALL
SitNative * sit_native_get_for_surface (SitSurface *surface);

SIT_AVAILABLE_IN_ALL
SitSurface *sit_native_get_surface     (SitNative *self);

SIT_AVAILABLE_IN_ALL
SitRenderer *sit_native_get_renderer   (SitNative *self);

SIT_AVAILABLE_IN_ALL
void         sit_native_get_surface_transform (SitNative *self,
                                               double    *x,
                                               double    *y);

G_END_DECLS

