/* -*- Mode: C; tab-width: 8; indent-tabs-mode: nil; c-basic-offset: 2 -*- */
/* GTK - The GIMP Toolkit
 * Copyright (C) 1995-1997 Peter Mattis, Spencer Kimball and Josh MacDonald
 * Copyright (C) 2019 Red Hat, Inc.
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

#include "sittextlayoutprivate.h"

G_BEGIN_DECLS

typedef struct _SitTextLineDisplayCache SitTextLineDisplayCache;

SitTextLineDisplayCache *sit_text_line_display_cache_new                (void);
void                     sit_text_line_display_cache_free               (SitTextLineDisplayCache *cache);
SitTextLineDisplay      *sit_text_line_display_cache_get                (SitTextLineDisplayCache *cache,
                                                                         SitTextLayout           *layout,
                                                                         SitTextLine             *line,
                                                                         gboolean                 size_only);
void                     sit_text_line_display_cache_delay_eviction     (SitTextLineDisplayCache *cache);
void                     sit_text_line_display_cache_set_cursor_line    (SitTextLineDisplayCache *cache,
                                                                         SitTextLine             *line);
void                     sit_text_line_display_cache_invalidate         (SitTextLineDisplayCache *cache);
void                     sit_text_line_display_cache_invalidate_cursors (SitTextLineDisplayCache *cache,
                                                                         SitTextLine             *line);
void                     sit_text_line_display_cache_invalidate_display (SitTextLineDisplayCache *cache,
                                                                         SitTextLineDisplay      *display,
                                                                         gboolean                 cursors_only);
void                     sit_text_line_display_cache_invalidate_line    (SitTextLineDisplayCache *cache,
                                                                         SitTextLine             *line);
void                     sit_text_line_display_cache_invalidate_range   (SitTextLineDisplayCache *cache,
                                                                         SitTextLayout           *layout,
                                                                         const SitTextIter       *begin,
                                                                         const SitTextIter       *end,
                                                                         gboolean                 cursors_only);
void                     sit_text_line_display_cache_invalidate_y_range (SitTextLineDisplayCache *cache,
                                                                         SitTextLayout           *layout,
                                                                         int                      y,
                                                                         int                      old_height,
                                                                         int                      new_height,
                                                                         gboolean                 cursors_only);
void                     sit_text_line_display_cache_set_mru_size       (SitTextLineDisplayCache *cache,
                                                                         guint                    mru_size);

G_END_DECLS

