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
 */

#pragma once

#include <sit/display.h>
#include <sit/sitenums.h>
#include <sit/sitsorter.h>

typedef struct _SitSortKeys SitSortKeys;
typedef struct _SitSortKeysClass SitSortKeysClass;

struct _SitSortKeys
{
  const SitSortKeysClass *klass;
  int ref_count;

  gsize key_size;
  gsize key_align; /* must be power of 2 */
  gboolean threadsafe;
};

struct _SitSortKeysClass
{
  void                  (* free)                                (SitSortKeys            *self);

  GCompareDataFunc key_compare;

  gboolean              (* is_compatible)                       (SitSortKeys            *self,
                                                                 SitSortKeys            *other);

  void                  (* init_key)                            (SitSortKeys            *self,
                                                                 gpointer                item,
                                                                 gpointer                key_memory);
  void                  (* clear_key)                           (SitSortKeys            *self,
                                                                 gpointer                key_memory);
  gboolean              threadsafe;
};

SitSortKeys *           sit_sort_keys_alloc                     (const SitSortKeysClass *klass,
                                                                 gsize                   size,
                                                                 gsize                   key_size,
                                                                 gsize                   key_align);
#define sit_sort_keys_new(_name, _klass, _key_size, _key_align) \
    ((_name *) sit_sort_keys_alloc ((_klass), sizeof (_name), (_key_size), (_key_align)))
SitSortKeys *           sit_sort_keys_ref                       (SitSortKeys            *self);
void                    sit_sort_keys_unref                     (SitSortKeys            *self);

SitSortKeys *           sit_sort_keys_new_equal                 (void);

gsize                   sit_sort_keys_get_key_size              (SitSortKeys            *self);
gsize                   sit_sort_keys_get_key_align             (SitSortKeys            *self);
GCompareDataFunc        sit_sort_keys_get_key_compare_func      (SitSortKeys            *self);
gboolean                sit_sort_keys_is_compatible             (SitSortKeys            *self,
                                                                 SitSortKeys            *other);
gboolean                sit_sort_keys_needs_clear_key           (SitSortKeys            *self);
gboolean                sit_sort_keys_is_threadsafe             (SitSortKeys            *self);

#define SIT_SORT_KEYS_ALIGN(_size,_align) (((_size) + (_align) - 1) & ~((_align) - 1))
static inline int
sit_sort_keys_compare (SitSortKeys *self,
                       gconstpointer a,
                       gconstpointer b)
{
  return self->klass->key_compare (a, b, self);
}
                       
static inline void
sit_sort_keys_init_key (SitSortKeys *self,
                        gpointer       item,
                        gpointer       key_memory)
{
  self->klass->init_key (self, item, key_memory);
}

static inline void
sit_sort_keys_clear_key (SitSortKeys *self,
                         gpointer       key_memory)
{
  if (self->klass->clear_key)
    self->klass->clear_key (self, key_memory);
}


