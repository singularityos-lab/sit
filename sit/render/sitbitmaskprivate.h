/*
 * Copyright © 2011 Red Hat Inc.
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

#include <glib.h>
#include "sit/render/sitallocatedbitmaskprivate.h"

G_BEGIN_DECLS

static inline SitBitmask *      _sit_bitmask_new                  (void);
static inline SitBitmask *      _sit_bitmask_copy                 (const SitBitmask  *mask);
static inline void              _sit_bitmask_free                 (SitBitmask        *mask);

static inline char *            _sit_bitmask_to_string            (const SitBitmask  *mask);
static inline void              _sit_bitmask_print                (const SitBitmask  *mask,
                                                                   GString           *string);

static inline SitBitmask *      _sit_bitmask_intersect            (SitBitmask        *mask,
                                                                   const SitBitmask  *other) G_GNUC_WARN_UNUSED_RESULT;
static inline SitBitmask *      _sit_bitmask_union                (SitBitmask        *mask,
                                                                   const SitBitmask  *other) G_GNUC_WARN_UNUSED_RESULT;
static inline SitBitmask *      _sit_bitmask_subtract             (SitBitmask        *mask,
                                                                   const SitBitmask  *other) G_GNUC_WARN_UNUSED_RESULT;

static inline gboolean          _sit_bitmask_get                  (const SitBitmask  *mask,
                                                                   guint              index_);
static inline SitBitmask *      _sit_bitmask_set                  (SitBitmask        *mask,
                                                                   guint              index_,
                                                                   gboolean           value) G_GNUC_WARN_UNUSED_RESULT;

static inline SitBitmask *      _sit_bitmask_invert_range         (SitBitmask        *mask,
                                                                   guint              start,
                                                                   guint              end) G_GNUC_WARN_UNUSED_RESULT;

static inline gboolean          _sit_bitmask_is_empty             (const SitBitmask  *mask);
static inline gboolean          _sit_bitmask_equals               (const SitBitmask  *mask,
                                                                   const SitBitmask  *other);
static inline gboolean          _sit_bitmask_intersects           (const SitBitmask  *mask,
                                                                   const SitBitmask  *other);


/* This is the actual implementation of the functions declared above.
 * We put it in a separate file so people don’t get scared from looking at this
 * file when reading source code.
 */
#include "sit/render/sitbitmaskprivateimpl.h"


G_END_DECLS

