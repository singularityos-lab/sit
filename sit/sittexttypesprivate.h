/* GTK - The GIMP Toolkit
 * gtktexttypes.h Copyright (C) 2000 Red Hat, Inc.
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
 * Modified by the GTK+ Team and others 1997-2000.  See the AUTHORS
 * file for a list of people on the GTK+ Team.  See the ChangeLog
 * files for a list of changes.  These files are distributed with
 * GTK+ at ftp://ftp.gtk.org/pub/gtk/.
 */

#pragma once

#include <sit/sit.h>
#include <sit/sittexttagprivate.h>

G_BEGIN_DECLS

/*
 * This is the PUBLIC representation of a text buffer.
 * SitTextBTree is the PRIVATE internal representation of it.
 */

typedef struct _SitTextBTree SitTextBTree;

typedef struct _SitTextCounter SitTextCounter;
typedef struct _SitTextLineSegment SitTextLineSegment;
typedef struct _SitTextLineSegmentClass SitTextLineSegmentClass;
typedef struct _SitTextToggleBody SitTextToggleBody;
typedef struct _SitTextMarkBody SitTextMarkBody;

/*
 * Declarations for variables shared among the text-related files:
 */

/* In sittextbtree.c */
extern G_GNUC_INTERNAL const SitTextLineSegmentClass sit_text_char_type;
extern G_GNUC_INTERNAL const SitTextLineSegmentClass sit_text_toggle_on_type;
extern G_GNUC_INTERNAL const SitTextLineSegmentClass sit_text_toggle_off_type;

/* In sittextmark.c */
extern G_GNUC_INTERNAL const SitTextLineSegmentClass sit_text_left_mark_type;
extern G_GNUC_INTERNAL const SitTextLineSegmentClass sit_text_right_mark_type;

/* In sittextchild.c */
extern G_GNUC_INTERNAL const SitTextLineSegmentClass sit_text_paintable_type;
extern G_GNUC_INTERNAL const SitTextLineSegmentClass sit_text_child_type;

/*
 * UTF 8 Stubs
 */

#define SIT_TEXT_UNKNOWN_CHAR 0xFFFC
#define SIT_TEXT_UNKNOWN_CHAR_UTF8_LEN 3
GDK_AVAILABLE_IN_ALL
const char *sit_text_unknown_char_utf8_gtk_tests_only (void);
extern const char _sit_text_unknown_char_utf8[SIT_TEXT_UNKNOWN_CHAR_UTF8_LEN+1];

GDK_AVAILABLE_IN_ALL
gboolean sit_text_byte_begins_utf8_char (const char *byte);

G_END_DECLS


