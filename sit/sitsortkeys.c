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

#include "config.h"

#include "sitsortkeysprivate.h"

#include "sitcssstyleprivate.h"
#include "sitstyleproviderprivate.h"

SitSortKeys *
sit_sort_keys_alloc (const SitSortKeysClass *klass,
                     gsize                   size,
                     gsize                   key_size,
                     gsize                   key_align)
{
  SitSortKeys *self;

  g_return_val_if_fail (key_align > 0, NULL);

  self = g_malloc0 (size);

  self->klass = klass;
  self->ref_count = 1;

  self->key_size = key_size;
  self->key_align = key_align;
  self->threadsafe = klass->threadsafe;

  return self;
}

gboolean
sit_sort_keys_is_threadsafe (SitSortKeys *self)
{
  return self->threadsafe;
}

SitSortKeys *
sit_sort_keys_ref (SitSortKeys *self)
{
  self->ref_count += 1;

  return self;
}

void
sit_sort_keys_unref (SitSortKeys *self)
{
  self->ref_count -= 1;
  if (self->ref_count > 0)
    return;

  self->klass->free (self);
}

gsize
sit_sort_keys_get_key_size (SitSortKeys *self)
{
  return self->key_size;
}

gsize
sit_sort_keys_get_key_align (SitSortKeys *self)
{
  return self->key_align;
}

GCompareDataFunc
sit_sort_keys_get_key_compare_func (SitSortKeys *self)
{
  return self->klass->key_compare;
}

gboolean
sit_sort_keys_is_compatible (SitSortKeys *self,
                             SitSortKeys *other)
{
  if (self == other)
    return TRUE;

  return self->klass->is_compatible (self, other);
}

gboolean
sit_sort_keys_needs_clear_key (SitSortKeys *self)
{
  return self->klass->clear_key != NULL;
}

static void
sit_equal_sort_keys_free (SitSortKeys *keys)
{
  g_free (keys);
}

static int
sit_equal_sort_keys_compare (gconstpointer a,
                             gconstpointer b,
                             gpointer      unused)
{
  return SIT_ORDERING_EQUAL;
}

static gboolean
sit_equal_sort_keys_is_compatible (SitSortKeys *keys,
                                   SitSortKeys *other)
{
  return keys->klass == other->klass;
}

static void
sit_equal_sort_keys_init_key (SitSortKeys *keys,
                               gpointer     item,
                               gpointer     key_memory)
{
}

static const SitSortKeysClass SIT_EQUAL_SORT_KEYS_CLASS =
{
  sit_equal_sort_keys_free,
  sit_equal_sort_keys_compare,
  sit_equal_sort_keys_is_compatible,
  sit_equal_sort_keys_init_key,
  NULL,
  TRUE
};

/*<private>
 * sit_sort_keys_new_equal:
 *
 * Creates a new SitSortKeys that compares every element as equal.
 * This is useful when sorters are in an invalid configuration.
 *
 * Returns: a new SitSortKeys
 **/
SitSortKeys *
sit_sort_keys_new_equal (void)
{
  return sit_sort_keys_new (SitSortKeys,
                            &SIT_EQUAL_SORT_KEYS_CLASS,
                            0, 1);
}

