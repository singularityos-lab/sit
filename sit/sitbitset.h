/*
 * Copyright © 2020 Benjamin Otte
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

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sittypes.h>

G_BEGIN_DECLS

#define SIT_TYPE_BITSET (sit_bitset_get_type ())

SIT_AVAILABLE_IN_ALL
GType                   sit_bitset_get_type                     (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitBitset *             sit_bitset_ref                          (SitBitset              *self);
SIT_AVAILABLE_IN_ALL
void                    sit_bitset_unref                        (SitBitset              *self);
G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitBitset, sit_bitset_unref)

SIT_AVAILABLE_IN_ALL
gboolean                sit_bitset_contains                     (const SitBitset        *self,
                                                                 guint                   value);
SIT_AVAILABLE_IN_ALL
gboolean                sit_bitset_is_empty                     (const SitBitset        *self);
SIT_AVAILABLE_IN_ALL
gboolean                sit_bitset_equals                       (const SitBitset        *self,
                                                                 const SitBitset        *other);
SIT_AVAILABLE_IN_ALL
guint64                 sit_bitset_get_size                     (const SitBitset        *self);
SIT_AVAILABLE_IN_ALL
guint64                 sit_bitset_get_size_in_range            (const SitBitset        *self,
                                                                 guint                   first,
                                                                 guint                   last);
SIT_AVAILABLE_IN_ALL
guint                   sit_bitset_get_nth                      (const SitBitset        *self,
                                                                 guint                   nth);
SIT_AVAILABLE_IN_ALL
guint                   sit_bitset_get_minimum                  (const SitBitset        *self);
SIT_AVAILABLE_IN_ALL
guint                   sit_bitset_get_maximum                  (const SitBitset        *self);

SIT_AVAILABLE_IN_ALL
SitBitset *             sit_bitset_new_empty                    (void);
SIT_AVAILABLE_IN_ALL
SitBitset *             sit_bitset_copy                         (const SitBitset        *self);
SIT_AVAILABLE_IN_ALL
SitBitset *             sit_bitset_new_range                    (guint                   start,
                                                                 guint                   n_items);

SIT_AVAILABLE_IN_ALL
void                    sit_bitset_remove_all                   (SitBitset              *self);
SIT_AVAILABLE_IN_ALL
gboolean                sit_bitset_add                          (SitBitset              *self,
                                                                 guint                   value);
SIT_AVAILABLE_IN_ALL
gboolean                sit_bitset_remove                       (SitBitset              *self,
                                                                 guint                   value);
SIT_AVAILABLE_IN_ALL
void                    sit_bitset_add_range                    (SitBitset              *self,
                                                                 guint                   start,
                                                                 guint                   n_items);
SIT_AVAILABLE_IN_ALL
void                    sit_bitset_remove_range                 (SitBitset              *self,
                                                                 guint                   start,
                                                                 guint                   n_items);
SIT_AVAILABLE_IN_ALL
void                    sit_bitset_add_range_closed             (SitBitset              *self,
                                                                 guint                   first,
                                                                 guint                   last);
SIT_AVAILABLE_IN_ALL
void                    sit_bitset_remove_range_closed          (SitBitset              *self,
                                                                 guint                   first,
                                                                 guint                   last);
SIT_AVAILABLE_IN_ALL
void                    sit_bitset_add_rectangle                (SitBitset              *self,
                                                                 guint                   start,
                                                                 guint                   width,
                                                                 guint                   height,
                                                                 guint                   stride);
SIT_AVAILABLE_IN_ALL
void                    sit_bitset_remove_rectangle             (SitBitset              *self,
                                                                 guint                   start,
                                                                 guint                   width,
                                                                 guint                   height,
                                                                 guint                   stride);

SIT_AVAILABLE_IN_ALL
void                    sit_bitset_union                        (SitBitset              *self,
                                                                 const SitBitset        *other);
SIT_AVAILABLE_IN_ALL
void                    sit_bitset_intersect                    (SitBitset              *self,
                                                                 const SitBitset        *other);
SIT_AVAILABLE_IN_ALL
void                    sit_bitset_subtract                     (SitBitset              *self,
                                                                 const SitBitset        *other);
SIT_AVAILABLE_IN_ALL
void                    sit_bitset_difference                   (SitBitset              *self,
                                                                 const SitBitset        *other);
SIT_AVAILABLE_IN_ALL
void                    sit_bitset_shift_left                   (SitBitset              *self,
                                                                 guint                   amount);
SIT_AVAILABLE_IN_ALL
void                    sit_bitset_shift_right                  (SitBitset              *self,
                                                                 guint                   amount);
SIT_AVAILABLE_IN_ALL
void                    sit_bitset_splice                       (SitBitset              *self,
                                                                 guint                   position,
                                                                 guint                   removed,
                                                                 guint                   added);

/**
 * SitBitsetIter:
 *
 * Iterates over the elements of a [struct@Sit.Bitset].
 *
 * `SitBitSetIter is an opaque, stack-allocated struct.
 *
 * Before a `SitBitsetIter` can be used, it needs to be initialized with
 * [func@Sit.BitsetIter.init_first], [func@Sit.BitsetIter.init_last]
 * or [func@Sit.BitsetIter.init_at].
 */
typedef struct _SitBitsetIter SitBitsetIter;

struct _SitBitsetIter
{
  /*< private >*/
  gpointer private_data[10];
};

SIT_AVAILABLE_IN_4_6
GType                   sit_bitset_iter_get_type                (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
gboolean                sit_bitset_iter_init_first              (SitBitsetIter          *iter,
                                                                 const SitBitset        *set,
                                                                 guint                  *value);
SIT_AVAILABLE_IN_ALL
gboolean                sit_bitset_iter_init_last               (SitBitsetIter          *iter,
                                                                 const SitBitset        *set,
                                                                 guint                  *value);
SIT_AVAILABLE_IN_ALL
gboolean                sit_bitset_iter_init_at                 (SitBitsetIter          *iter,
                                                                 const SitBitset        *set,
                                                                 guint                   target,
                                                                 guint                  *value);
SIT_AVAILABLE_IN_ALL
gboolean                sit_bitset_iter_next                    (SitBitsetIter          *iter,
                                                                 guint                  *value);
SIT_AVAILABLE_IN_ALL
gboolean                sit_bitset_iter_previous                (SitBitsetIter          *iter,
                                                                 guint                  *value);
SIT_AVAILABLE_IN_ALL
guint                   sit_bitset_iter_get_value               (const SitBitsetIter    *iter);
SIT_AVAILABLE_IN_ALL
gboolean                sit_bitset_iter_is_valid                (const SitBitsetIter    *iter);

G_END_DECLS

