/* GTK - The GIMP Toolkit
 * Copyright (C) 2023 Benjamin Otte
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

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif


#include <sit/display.h>
#include <sit/sitenums.h>
#include <sit/sittypes.h>

#include <graphene.h>

G_BEGIN_DECLS

#define SIT_TYPE_SCROLL_INFO    (sit_scroll_info_get_type ())

SIT_AVAILABLE_IN_4_12
GType                   sit_scroll_info_get_type                (void) G_GNUC_CONST;
SIT_AVAILABLE_IN_4_12
SitScrollInfo *         sit_scroll_info_new                     (void);

SIT_AVAILABLE_IN_4_12
SitScrollInfo *         sit_scroll_info_ref                     (SitScrollInfo           *self);
SIT_AVAILABLE_IN_4_12
void                    sit_scroll_info_unref                   (SitScrollInfo           *self);

SIT_AVAILABLE_IN_4_12
void                    sit_scroll_info_set_enable_horizontal   (SitScrollInfo           *self,
                                                                 gboolean                 horizontal);
SIT_AVAILABLE_IN_4_12
gboolean                sit_scroll_info_get_enable_horizontal   (SitScrollInfo           *self);

SIT_AVAILABLE_IN_4_12
void                    sit_scroll_info_set_enable_vertical     (SitScrollInfo           *self,
                                                                 gboolean                 vertical);
SIT_AVAILABLE_IN_4_12
gboolean                sit_scroll_info_get_enable_vertical     (SitScrollInfo           *self);


G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitScrollInfo, sit_scroll_info_unref)

G_END_DECLS

