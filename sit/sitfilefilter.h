/* GTK - The GIMP Toolkit
 * sitfilefilter.h: Filters for selecting a file subset
 * Copyright (C) 2003, Red Hat, Inc.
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

#include <glib-object.h>
#include <sit/display.h>

G_BEGIN_DECLS

#define SIT_TYPE_FILE_FILTER              (sit_file_filter_get_type ())
#define SIT_FILE_FILTER(obj)              (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_FILE_FILTER, SitFileFilter))
#define SIT_IS_FILE_FILTER(obj)           (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_FILE_FILTER))

typedef struct _SitFileFilter     SitFileFilter;

SIT_AVAILABLE_IN_ALL
GType           sit_file_filter_get_type           (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitFileFilter * sit_file_filter_new                (void);
SIT_AVAILABLE_IN_ALL
void            sit_file_filter_set_name           (SitFileFilter *filter,
                                                    const char    *name);
SIT_AVAILABLE_IN_ALL
const char *    sit_file_filter_get_name           (SitFileFilter *filter);

SIT_AVAILABLE_IN_ALL
void            sit_file_filter_add_mime_type      (SitFileFilter *filter,
                                                    const char    *mime_type);

SIT_AVAILABLE_IN_4_22
void            sit_file_filter_add_mime_types (SitFileFilter  *filter,
                                                const char    **mime_types);

SIT_AVAILABLE_IN_ALL
void            sit_file_filter_add_pattern        (SitFileFilter *filter,
                                                    const char    *pattern);

SIT_AVAILABLE_IN_4_4
void            sit_file_filter_add_suffix         (SitFileFilter *filter,
                                                    const char    *suffix);

SIT_AVAILABLE_IN_ALL
void            sit_file_filter_add_image_formats  (SitFileFilter *filter);

SIT_AVAILABLE_IN_ALL
const char **   sit_file_filter_get_attributes     (SitFileFilter *filter);

SIT_AVAILABLE_IN_ALL
GVariant      * sit_file_filter_to_gvariant        (SitFileFilter *filter);
SIT_AVAILABLE_IN_ALL
SitFileFilter * sit_file_filter_new_from_gvariant  (GVariant      *variant);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitFileFilter, g_object_unref)

G_END_DECLS

