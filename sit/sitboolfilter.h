/*
 * Copyright © 2020 Benjamin Otte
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

#include <sit/sitexpression.h>
#include <sit/sitfilter.h>

G_BEGIN_DECLS

#define SIT_TYPE_BOOL_FILTER             (sit_bool_filter_get_type ())
SIT_AVAILABLE_IN_ALL
G_DECLARE_FINAL_TYPE (SitBoolFilter, sit_bool_filter, SIT, BOOL_FILTER, SitFilter)

SIT_AVAILABLE_IN_ALL
SitBoolFilter *         sit_bool_filter_new                     (SitExpression          *expression);

SIT_AVAILABLE_IN_ALL
SitExpression *         sit_bool_filter_get_expression          (SitBoolFilter          *self);
SIT_AVAILABLE_IN_ALL
void                    sit_bool_filter_set_expression          (SitBoolFilter          *self,
                                                                 SitExpression          *expression);
SIT_AVAILABLE_IN_ALL
gboolean                sit_bool_filter_get_invert              (SitBoolFilter          *self);
SIT_AVAILABLE_IN_ALL
void                    sit_bool_filter_set_invert              (SitBoolFilter          *self,
                                                                 gboolean                invert);


G_END_DECLS

