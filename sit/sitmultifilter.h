/*
 * Copyright © 2019 Benjamin Otte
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

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitfilter.h>
#include <sit/sittypes.h>

G_BEGIN_DECLS

#define SIT_TYPE_MULTI_FILTER             (sit_multi_filter_get_type ())
GDK_AVAILABLE_IN_ALL
GDK_DECLARE_INTERNAL_TYPE (SitMultiFilter, sit_multi_filter, SIT, MULTI_FILTER, SitFilter)

GDK_AVAILABLE_IN_ALL
void                    sit_multi_filter_append                 (SitMultiFilter         *self,
                                                                 SitFilter              *filter);
GDK_AVAILABLE_IN_ALL
void                    sit_multi_filter_remove                 (SitMultiFilter         *self,
                                                                 guint                   position);

#define SIT_TYPE_ANY_FILTER             (sit_any_filter_get_type ())
GDK_AVAILABLE_IN_ALL
GDK_DECLARE_INTERNAL_TYPE (SitAnyFilter, sit_any_filter, SIT, ANY_FILTER, SitMultiFilter)
GDK_AVAILABLE_IN_ALL
SitAnyFilter *          sit_any_filter_new                      (void);

#define SIT_TYPE_EVERY_FILTER             (sit_every_filter_get_type ())
GDK_AVAILABLE_IN_ALL
GDK_DECLARE_INTERNAL_TYPE (SitEveryFilter, sit_every_filter, SIT, EVERY_FILTER, SitMultiFilter)
GDK_AVAILABLE_IN_ALL
SitEveryFilter *        sit_every_filter_new                    (void);


G_END_DECLS

