/*
 * Copyright © 2019 Matthias Clasen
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

#include <sit/sitexpression.h>
#include <sit/sitsorter.h>

G_BEGIN_DECLS

#define SIT_TYPE_STRING_SORTER             (sit_string_sorter_get_type ())
GDK_AVAILABLE_IN_ALL
G_DECLARE_FINAL_TYPE (SitStringSorter, sit_string_sorter, SIT, STRING_SORTER, SitSorter)

GDK_AVAILABLE_IN_ALL
SitStringSorter *       sit_string_sorter_new                   (SitExpression          *expression);

GDK_AVAILABLE_IN_ALL
SitExpression *         sit_string_sorter_get_expression        (SitStringSorter        *self);
GDK_AVAILABLE_IN_ALL
void                    sit_string_sorter_set_expression        (SitStringSorter        *self,
                                                                 SitExpression          *expression);
GDK_AVAILABLE_IN_ALL
gboolean                sit_string_sorter_get_ignore_case       (SitStringSorter        *self);
GDK_AVAILABLE_IN_ALL
void                    sit_string_sorter_set_ignore_case       (SitStringSorter        *self,
                                                                 gboolean                ignore_case);

/**
 * SitCollation:
 * @SIT_COLLATION_NONE: Don't do any collation
 * @SIT_COLLATION_UNICODE: Use [func@GLib.utf8_collate_key]
 * @SIT_COLLATION_FILENAME: Use [func@GLib.utf8_collate_key_for_filename]
 *
 * Describes how a [class@Sit.StringSorter] turns strings into sort keys to
 * compare them.
 *
 * Note that the result of sorting will in general depend on the current locale
 * unless the mode is @SIT_COLLATION_NONE.
 *
 * Since: 4.10
 */
typedef enum
{
  SIT_COLLATION_NONE,
  SIT_COLLATION_UNICODE,
  SIT_COLLATION_FILENAME
} SitCollation;

GDK_AVAILABLE_IN_4_10
void                    sit_string_sorter_set_collation         (SitStringSorter        *self,
                                                                 SitCollation            collation);

GDK_AVAILABLE_IN_4_10
SitCollation            sit_string_sorter_get_collation         (SitStringSorter        *self);

G_END_DECLS

