/* GTK - The GIMP Toolkit
 * sittextbufferprivate.h Copyright (C) 2015 Red Hat, Inc.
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

#include <sit/sittextbuffer.h>
#include "sittexttypesprivate.h"

G_BEGIN_DECLS

void            _sit_text_buffer_spew                  (SitTextBuffer      *buffer);

SitTextBTree*   _sit_text_buffer_get_btree             (SitTextBuffer      *buffer);

const PangoLogAttr* _sit_text_buffer_get_line_log_attrs (SitTextBuffer     *buffer,
                                                         const SitTextIter *anywhere_in_line,
                                                         int               *char_len);

void _sit_text_buffer_notify_will_remove_tag (SitTextBuffer *buffer,
                                              SitTextTag    *tag);


const char *sit_justification_to_string (SitJustification just);
const char *sit_text_direction_to_string (SitTextDirection direction);
const char *sit_wrap_mode_to_string (SitWrapMode wrap_mode);

void sit_text_buffer_add_run_attributes (SitTextBuffer   *buffer,
                                         int              offset,
                                         GHashTable      *attributes,
                                         int             *start_offset,
                                         int             *end_offset);

G_END_DECLS
