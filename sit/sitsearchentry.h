/* GTK - The GIMP Toolkit
 * Copyright (C) 2012 Red Hat, Inc.
 *
 * Authors:
 * - Bastien Nocera <bnocera@redhat.com>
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

/*
 * Modified by the GTK+ Team and others 2012.  See the AUTHORS
 * file for a list of people on the GTK+ Team.  See the ChangeLog
 * files for a list of changes.  These files are distributed with
 * GTK+ at ftp://ftp.gtk.org/pub/gtk/.
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitentry.h>

G_BEGIN_DECLS

#define SIT_TYPE_SEARCH_ENTRY                 (sit_search_entry_get_type ())
#define SIT_SEARCH_ENTRY(obj)                 (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_SEARCH_ENTRY, SitSearchEntry))
#define SIT_IS_SEARCH_ENTRY(obj)              (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_SEARCH_ENTRY))

typedef struct _SitSearchEntry       SitSearchEntry;

GDK_AVAILABLE_IN_ALL
GType           sit_search_entry_get_type       (void) G_GNUC_CONST;

GDK_AVAILABLE_IN_ALL
SitWidget*      sit_search_entry_new            (void);

GDK_AVAILABLE_IN_ALL
void            sit_search_entry_set_key_capture_widget (SitSearchEntry *entry,
                                                         SitWidget      *widget);
GDK_AVAILABLE_IN_ALL
SitWidget*      sit_search_entry_get_key_capture_widget (SitSearchEntry *entry);

GDK_AVAILABLE_IN_4_8
void sit_search_entry_set_search_delay (SitSearchEntry *entry,
                                        guint delay);
GDK_AVAILABLE_IN_4_8
guint sit_search_entry_get_search_delay (SitSearchEntry *entry);

GDK_AVAILABLE_IN_4_10
void            sit_search_entry_set_placeholder_text (SitSearchEntry *entry,
                                                       const char     *text);
GDK_AVAILABLE_IN_4_10
const char *    sit_search_entry_get_placeholder_text (SitSearchEntry *entry);

GDK_AVAILABLE_IN_4_14
void            sit_search_entry_set_input_purpose (SitSearchEntry  *entry,
                                                    SitInputPurpose  purpose);
GDK_AVAILABLE_IN_4_14
SitInputPurpose sit_search_entry_get_input_purpose (SitSearchEntry *entry);

GDK_AVAILABLE_IN_4_14
void            sit_search_entry_set_input_hints (SitSearchEntry *entry,
                                                  SitInputHints   hints);
GDK_AVAILABLE_IN_4_14
SitInputHints   sit_search_entry_get_input_hints (SitSearchEntry *entry);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitSearchEntry, g_object_unref)

G_END_DECLS

