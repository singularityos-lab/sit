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
 * License along with this library; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
 *
 * Authors: Benjamin Otte <otte@gnome.org>
 */

#pragma once

#include <glib.h>

G_BEGIN_DECLS

typedef struct _SitBitmask SitBitmask;

#define _sit_bitmask_to_bits(mask) \
  (GPOINTER_TO_SIZE (mask) >> ((gsize) 1))

#define _sit_bitmask_from_bits(bits) \
  GSIZE_TO_POINTER ((((gsize) (bits)) << 1) | 1)

#define _sit_bitmask_is_allocated(mask) \
  (!(GPOINTER_TO_SIZE (mask) & 1))

#define SIT_BITMASK_N_DIRECT_BITS (sizeof (gsize) * 8 - 1)


SitBitmask *   _sit_allocated_bitmask_copy              (const SitBitmask  *mask);
void           _sit_allocated_bitmask_free              (SitBitmask        *mask);

char *         _sit_allocated_bitmask_to_string         (const SitBitmask  *mask);
void           _sit_allocated_bitmask_print             (const SitBitmask  *mask,
                                                         GString           *string);

SitBitmask *   _sit_allocated_bitmask_intersect         (SitBitmask        *mask,
                                                         const SitBitmask  *other) G_GNUC_WARN_UNUSED_RESULT;
SitBitmask *   _sit_allocated_bitmask_union             (SitBitmask        *mask,
                                                         const SitBitmask  *other) G_GNUC_WARN_UNUSED_RESULT;
SitBitmask *   _sit_allocated_bitmask_subtract          (SitBitmask        *mask,
                                                         const SitBitmask  *other) G_GNUC_WARN_UNUSED_RESULT;

gboolean       _sit_allocated_bitmask_get               (const SitBitmask  *mask,
                                                         guint              index_);
SitBitmask *   _sit_allocated_bitmask_set               (SitBitmask        *mask,
                                                         guint              index_,
                                                         gboolean           value) G_GNUC_WARN_UNUSED_RESULT;

SitBitmask *   _sit_allocated_bitmask_invert_range      (SitBitmask        *mask,
                                                         guint              start,
                                                         guint              end) G_GNUC_WARN_UNUSED_RESULT;

gboolean       _sit_allocated_bitmask_equals            (const SitBitmask  *mask,
                                                         const SitBitmask  *other);
gboolean       _sit_allocated_bitmask_intersects        (const SitBitmask  *mask,
                                                         const SitBitmask  *other);

G_END_DECLS

