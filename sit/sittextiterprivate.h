/* GTK - The GIMP Toolkit
 * sittextiterprivate.h Copyright (C) 2000 Red Hat, Inc.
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

#include <sit/sittextiter.h>

G_BEGIN_DECLS

#include <sit/sittextiter.h>
#include <sit/sittextbtreeprivate.h>
#include <sit/sittextattributesprivate.h>

SitTextLineSegment *_sit_text_iter_get_indexable_segment      (const SitTextIter *iter);
SitTextLineSegment *_sit_text_iter_get_any_segment            (const SitTextIter *iter);
SitTextLine *       _sit_text_iter_get_text_line              (const SitTextIter *iter);
SitTextBTree *      _sit_text_iter_get_btree                  (const SitTextIter *iter);
gboolean            _sit_text_iter_forward_indexable_segment  (SitTextIter       *iter);
gboolean            _sit_text_iter_backward_indexable_segment (SitTextIter       *iter);
int                 _sit_text_iter_get_segment_byte           (const SitTextIter *iter);
int                 _sit_text_iter_get_segment_char           (const SitTextIter *iter);
gboolean            _sit_text_iter_same_line                  (const SitTextIter *lhs,
                                                               const SitTextIter *rhs);

gboolean       sit_text_iter_get_attributes (const SitTextIter *iter,
                                             SitTextAttributes *values);

/* debug */
void _sit_text_iter_check (const SitTextIter *iter);

G_END_DECLS



