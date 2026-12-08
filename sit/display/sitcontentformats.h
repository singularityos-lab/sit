/* GTK - The GIMP Toolkit
 * Copyright (C) 2017 Benjamin Otte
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

#define SIT_TYPE_CONTENT_FORMATS    (sit_content_formats_get_type ())

SIT_AVAILABLE_IN_ALL
const char *            sit_intern_mime_type                    (const char                     *string);

SIT_AVAILABLE_IN_ALL
GType                   sit_content_formats_get_type            (void) G_GNUC_CONST;
SIT_AVAILABLE_IN_ALL
SitContentFormats *     sit_content_formats_new                 (const char                    **mime_types,
                                                                 guint                           n_mime_types);
SIT_AVAILABLE_IN_ALL
SitContentFormats *     sit_content_formats_new_for_gtype       (GType                           type);
SIT_AVAILABLE_IN_4_4
SitContentFormats *     sit_content_formats_parse               (const char                     *string);
SIT_AVAILABLE_IN_ALL
SitContentFormats *     sit_content_formats_ref                 (SitContentFormats              *formats);
SIT_AVAILABLE_IN_ALL
void                    sit_content_formats_unref               (SitContentFormats              *formats);

SIT_AVAILABLE_IN_ALL
void                    sit_content_formats_print               (SitContentFormats              *formats,
                                                                 GString                        *string);
SIT_AVAILABLE_IN_ALL
char *                  sit_content_formats_to_string           (SitContentFormats              *formats);

SIT_AVAILABLE_IN_ALL
const GType *           sit_content_formats_get_gtypes          (const SitContentFormats        *formats,
                                                                 gsize                          *n_gtypes);
SIT_AVAILABLE_IN_ALL
const char * const *    sit_content_formats_get_mime_types      (const SitContentFormats        *formats,
                                                                 gsize                          *n_mime_types);

SIT_AVAILABLE_IN_ALL
SitContentFormats *     sit_content_formats_union               (SitContentFormats              *first,
                                                                 const SitContentFormats        *second) G_GNUC_WARN_UNUSED_RESULT;
SIT_AVAILABLE_IN_ALL
gboolean                sit_content_formats_match               (const SitContentFormats        *first,
                                                                 const SitContentFormats        *second);
SIT_AVAILABLE_IN_ALL
GType                   sit_content_formats_match_gtype         (const SitContentFormats        *first,
                                                                 const SitContentFormats        *second);
SIT_AVAILABLE_IN_ALL
const char *            sit_content_formats_match_mime_type     (const SitContentFormats        *first,
                                                                 const SitContentFormats        *second);
SIT_AVAILABLE_IN_ALL
gboolean                sit_content_formats_contain_gtype       (const SitContentFormats        *formats,
                                                                 GType                           type);
SIT_AVAILABLE_IN_ALL
gboolean                sit_content_formats_contain_mime_type   (const SitContentFormats        *formats,
                                                                 const char                     *mime_type);

SIT_AVAILABLE_IN_4_18
gboolean sit_content_formats_is_empty                           (SitContentFormats              *formats);

#define SIT_TYPE_CONTENT_FORMATS_BUILDER (sit_content_formats_builder_get_type ())

typedef struct _SitContentFormatsBuilder SitContentFormatsBuilder;

SIT_AVAILABLE_IN_ALL
GType                   sit_content_formats_builder_get_type    (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitContentFormatsBuilder *sit_content_formats_builder_new        (void);
SIT_AVAILABLE_IN_ALL
SitContentFormatsBuilder *sit_content_formats_builder_ref       (SitContentFormatsBuilder       *builder);
SIT_AVAILABLE_IN_ALL
void                    sit_content_formats_builder_unref       (SitContentFormatsBuilder       *builder);
SIT_AVAILABLE_IN_ALL
SitContentFormats *     sit_content_formats_builder_free_to_formats (SitContentFormatsBuilder  *builder) G_GNUC_WARN_UNUSED_RESULT;
SIT_AVAILABLE_IN_ALL
SitContentFormats *     sit_content_formats_builder_to_formats  (SitContentFormatsBuilder  *builder) G_GNUC_WARN_UNUSED_RESULT;
SIT_AVAILABLE_IN_ALL
void                    sit_content_formats_builder_add_formats (SitContentFormatsBuilder       *builder,
                                                                 const SitContentFormats        *formats);
SIT_AVAILABLE_IN_ALL
void                    sit_content_formats_builder_add_mime_type(SitContentFormatsBuilder      *builder,
                                                                 const char                     *mime_type);
SIT_AVAILABLE_IN_ALL
void                    sit_content_formats_builder_add_gtype   (SitContentFormatsBuilder       *builder,
                                                                 GType                           type);


G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitContentFormats, sit_content_formats_unref)

/* dunno where else to put this */
#define SIT_TYPE_FILE_LIST (sit_file_list_get_type ())
SIT_AVAILABLE_IN_ALL
GType sit_file_list_get_type (void) G_GNUC_CONST;

/**
 * SitFileList:
 *
 * An opaque type representing a list of files.
 *
 * Since: 4.6
 */
typedef struct _SitFileList SitFileList;

SIT_AVAILABLE_IN_4_6
GSList *        sit_file_list_get_files (SitFileList *file_list);
SIT_AVAILABLE_IN_4_8
SitFileList *   sit_file_list_new_from_list (GSList *files);
SIT_AVAILABLE_IN_4_8
SitFileList *   sit_file_list_new_from_array (GFile **files,
                                              gsize   n_files);

G_END_DECLS

