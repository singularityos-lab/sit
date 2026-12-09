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

#include <sit/sitexpression.h>
#include <sit/sitfilter.h>

G_BEGIN_DECLS

/**
 * SitStringFilterMatchMode:
 * @SIT_STRING_FILTER_MATCH_MODE_EXACT: The search string and
 *   text must match exactly
 * @SIT_STRING_FILTER_MATCH_MODE_SUBSTRING: The search string
 *   must be contained as a substring inside the text
 * @SIT_STRING_FILTER_MATCH_MODE_PREFIX: The text must begin
 *   with the search string
 *
 * Specifies how search strings are matched inside text.
 */
typedef enum {
  SIT_STRING_FILTER_MATCH_MODE_EXACT,
  SIT_STRING_FILTER_MATCH_MODE_SUBSTRING,
  SIT_STRING_FILTER_MATCH_MODE_PREFIX
} SitStringFilterMatchMode;

#define SIT_TYPE_STRING_FILTER             (sit_string_filter_get_type ())
SIT_AVAILABLE_IN_ALL
G_DECLARE_FINAL_TYPE (SitStringFilter, sit_string_filter, SIT, STRING_FILTER, SitFilter)

SIT_AVAILABLE_IN_ALL
SitStringFilter *       sit_string_filter_new                   (SitExpression          *expression);

SIT_AVAILABLE_IN_ALL
const char *            sit_string_filter_get_search            (SitStringFilter        *self);
SIT_AVAILABLE_IN_ALL
void                    sit_string_filter_set_search            (SitStringFilter        *self,
                                                                 const char             *search);
SIT_AVAILABLE_IN_ALL
SitExpression *         sit_string_filter_get_expression        (SitStringFilter        *self);
SIT_AVAILABLE_IN_ALL
void                    sit_string_filter_set_expression        (SitStringFilter        *self,
                                                                 SitExpression          *expression);
SIT_AVAILABLE_IN_ALL
gboolean                sit_string_filter_get_ignore_case       (SitStringFilter        *self);
SIT_AVAILABLE_IN_ALL
void                    sit_string_filter_set_ignore_case       (SitStringFilter        *self,
                                                                 gboolean                ignore_case);
SIT_AVAILABLE_IN_ALL
SitStringFilterMatchMode sit_string_filter_get_match_mode       (SitStringFilter        *self);
SIT_AVAILABLE_IN_ALL
void                     sit_string_filter_set_match_mode       (SitStringFilter        *self,
                                                                 SitStringFilterMatchMode mode);



G_END_DECLS

