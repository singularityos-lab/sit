/* GTK - The GIMP Toolkit
 * Copyright (C) 1995-1997 Peter Mattis, Spencer Kimball and Josh MacDonald
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.	 See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

/*
 * Modified by the GTK+ Team and others 1997-2000.  See the AUTHORS
 * file for a list of people on the GTK+ Team.  See the ChangeLog
 * files for a list of changes.  These files are distributed with
 * GTK+ at ftp://ftp.gtk.org/pub/gtk/.
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sittexttag.h>

G_BEGIN_DECLS

/**
 * SitTextTagTableForeach:
 * @tag: the `SitTextTag`
 * @data: (closure): data passed to sit_text_tag_table_foreach()
 *
 * A function used with sit_text_tag_table_foreach(),
 * to iterate over every `SitTextTag` inside a `SitTextTagTable`.
 */
typedef void (* SitTextTagTableForeach) (SitTextTag *tag, gpointer data);

#define SIT_TYPE_TEXT_TAG_TABLE            (sit_text_tag_table_get_type ())
#define SIT_TEXT_TAG_TABLE(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_TEXT_TAG_TABLE, SitTextTagTable))
#define SIT_IS_TEXT_TAG_TABLE(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_TEXT_TAG_TABLE))

GDK_AVAILABLE_IN_ALL
GType          sit_text_tag_table_get_type (void) G_GNUC_CONST;

GDK_AVAILABLE_IN_ALL
SitTextTagTable *sit_text_tag_table_new      (void);
GDK_AVAILABLE_IN_ALL
gboolean         sit_text_tag_table_add      (SitTextTagTable        *table,
                                              SitTextTag             *tag);
GDK_AVAILABLE_IN_ALL
void             sit_text_tag_table_remove   (SitTextTagTable        *table,
                                              SitTextTag             *tag);
GDK_AVAILABLE_IN_ALL
SitTextTag      *sit_text_tag_table_lookup   (SitTextTagTable        *table,
                                              const char             *name);
GDK_AVAILABLE_IN_ALL
void             sit_text_tag_table_foreach  (SitTextTagTable        *table,
                                              SitTextTagTableForeach  func,
                                              gpointer                data);
GDK_AVAILABLE_IN_ALL
int              sit_text_tag_table_get_size (SitTextTagTable        *table);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitTextTagTable, g_object_unref)

G_END_DECLS

