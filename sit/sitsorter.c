/*
 * Copyright © 2019 Matthias Clasen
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
 * Authors: Matthias Clasen <mclasen@redhat.com>
 */

#include "config.h"

#include "sitsorterprivate.h"

#include <glib/gi18n-lib.h>
#include "sittypebuiltins.h"
#include "sitprivate.h"

/**
 * SitSorter:
 *
 * Describes sorting criteria for a [class@Sit.SortListModel].
 *
 * Its primary user is [class@Sit.SortListModel]
 *
 * The model will use a sorter to determine the order in which
 * its items should appear by calling [method@Sit.Sorter.compare]
 * for pairs of items.
 *
 * Sorters may change their sorting behavior through their lifetime.
 * In that case, they will emit the [signal@Sit.Sorter::changed] signal
 * to notify that the sort order is no longer valid and should be updated
 * by calling sit_sorter_compare() again.
 *
 * SIT provides various pre-made sorter implementations for common sorting
 * operations. [class@Sit.ColumnView] has built-in support for sorting lists
 * via the [property@Sit.ColumnViewColumn:sorter] property, where the user can
 * change the sorting by clicking on list headers.
 *
 * Of course, in particular for large lists, it is also possible to subclass
 * `SitSorter` and provide one's own sorter.
 */

typedef struct _SitSorterPrivate SitSorterPrivate;
typedef struct _SitDefaultSortKeys SitDefaultSortKeys;

struct _SitSorterPrivate
{
  SitSortKeys *keys;
};

struct _SitDefaultSortKeys
{
  SitSortKeys keys;
  SitSorter *sorter;
};

enum {
  CHANGED,
  LAST_SIGNAL
};

G_DEFINE_TYPE_WITH_PRIVATE (SitSorter, sit_sorter, G_TYPE_OBJECT)

static guint signals[LAST_SIGNAL] = { 0 };

static SitOrdering
sit_sorter_default_compare (SitSorter *self,
                            gpointer   item1,
                            gpointer   item2)
{
  g_critical ("Sorter of type '%s' does not implement SitSorter::compare", G_OBJECT_TYPE_NAME (self));

  return SIT_ORDERING_EQUAL;
}

static SitSorterOrder
sit_sorter_default_get_order (SitSorter *self)
{
  return SIT_SORTER_ORDER_PARTIAL;
}

static void
sit_sorter_dispose (GObject *object)
{
  SitSorter *self = SIT_SORTER (object);
  SitSorterPrivate *priv = sit_sorter_get_instance_private (self);

  g_clear_pointer (&priv->keys, sit_sort_keys_unref);

  G_OBJECT_CLASS (sit_sorter_parent_class)->dispose (object);
}

static void
sit_sorter_class_init (SitSorterClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);

  object_class->dispose = sit_sorter_dispose;

  class->compare = sit_sorter_default_compare;
  class->get_order = sit_sorter_default_get_order;

  /**
   * SitSorter::changed:
   * @self: The `SitSorter`
   * @change: how the sorter changed
   *
   * Emitted whenever the sorter changed.
   *
   * Users of the sorter should then update the sort order
   * again via sit_sorter_compare().
   *
   * [class@Sit.SortListModel] handles this signal automatically.
   *
   * Depending on the @change parameter, it may be possible to update
   * the sort order without a full resorting. Refer to the
   * [enum@Sit.SorterChange] documentation for details.
   */
  signals[CHANGED] =
    g_signal_new (I_("changed"),
                  G_TYPE_FROM_CLASS (class),
                  G_SIGNAL_RUN_LAST,
                  0,
                  NULL, NULL,
                  g_cclosure_marshal_VOID__ENUM,
                  G_TYPE_NONE, 1,
                  SIT_TYPE_SORTER_CHANGE);
  g_signal_set_va_marshaller (signals[CHANGED],
                              G_TYPE_FROM_CLASS (class),
                              g_cclosure_marshal_VOID__ENUMv);
}

static void
sit_sorter_init (SitSorter *self)
{
}

/**
 * sit_sorter_compare:
 * @self: a `SitSorter`
 * @item1: (type GObject) (transfer none): first item to compare
 * @item2: (type GObject) (transfer none): second item to compare
 *
 * Compares two given items according to the sort order implemented
 * by the sorter.
 *
 * Sorters implement a partial order:
 *
 * * It is reflexive, ie a = a
 * * It is antisymmetric, ie if a < b and b < a, then a = b
 * * It is transitive, ie given any 3 items with a ≤ b and b ≤ c,
 *   then a ≤ c
 *
 * The sorter may signal it conforms to additional constraints
 * via the return value of [method@Sit.Sorter.get_order].
 *
 * Returns: %SIT_ORDERING_EQUAL if @item1 == @item2,
 *   %SIT_ORDERING_SMALLER if @item1 < @item2,
 *   %SIT_ORDERING_LARGER if @item1 > @item2
 */
SitOrdering
sit_sorter_compare (SitSorter *self,
                    gpointer   item1,
                    gpointer   item2)
{
  SitOrdering result;

  /* We turn this off because sit_sorter_compare() is called so much that it's too expensive */
  /* g_return_val_if_fail (SIT_IS_SORTER (self), SIT_ORDERING_EQUAL); */
  g_return_val_if_fail (item1 && item2, SIT_ORDERING_EQUAL);

  if (item1 == item2)
    return SIT_ORDERING_EQUAL;

  result = SIT_SORTER_GET_CLASS (self)->compare (self, item1, item2);

#ifdef G_ENABLE_DEBUG
  if (result < -1 || result > 1)
    {
      g_critical ("A sorter of type \"%s\" returned %d, which is not a valid SitOrdering result.\n"
                  "Did you forget to call sit_ordering_from_cmpfunc()?",
                  G_OBJECT_TYPE_NAME (self), (int) result);
    }
#endif

  return result;
}

/**
 * sit_sorter_get_order:
 * @self: a `SitSorter`
 *
 * Gets the order that @self conforms to.
 *
 * See [enum@Sit.SorterOrder] for details
 * of the possible return values.
 *
 * This function is intended to allow optimizations.
 *
 * Returns: The order
 */
SitSorterOrder
sit_sorter_get_order (SitSorter *self)
{
  g_return_val_if_fail (SIT_IS_SORTER (self), SIT_SORTER_ORDER_PARTIAL);

  return SIT_SORTER_GET_CLASS (self)->get_order (self);
}

static int
sit_default_sort_keys_compare (gconstpointer a,
                               gconstpointer b,
                               gpointer      data)
{
  SitDefaultSortKeys *self = data;
  gpointer *key_a = (gpointer *) a;
  gpointer *key_b = (gpointer *) b;

  return sit_sorter_compare (self->sorter, *key_a, *key_b);
}

static void
sit_default_sort_keys_free (SitSortKeys *keys)
{
  SitDefaultSortKeys *self = (SitDefaultSortKeys *) keys;

  g_object_unref (self->sorter);

  g_free (self);
}

static gboolean
sit_default_sort_keys_is_compatible (SitSortKeys *keys,
                                     SitSortKeys *other)
{
  if (keys->klass != other->klass)
    return FALSE;

  return TRUE;
}

static void
sit_default_sort_keys_init_key (SitSortKeys *self,
                                gpointer     item,
                                gpointer     key_memory)
{
  gpointer *key = (gpointer *) key_memory;

  *key = g_object_ref (item);
}

static void
sit_default_sort_keys_clear_key (SitSortKeys *self,
                                 gpointer     key_memory)
{
  gpointer *key = (gpointer *) key_memory;

  g_object_unref (*key);
}

static const SitSortKeysClass SIT_DEFAULT_SORT_KEYS_CLASS = 
{
  sit_default_sort_keys_free,
  sit_default_sort_keys_compare,
  sit_default_sort_keys_is_compatible,
  sit_default_sort_keys_init_key,
  sit_default_sort_keys_clear_key,
};

/*<private>
 * sit_sorter_get_keys:
 * @self: a `SitSorter`
 *
 * Gets a `SitSortKeys` that can be used as an alternative to
 * @self for faster sorting.
 *
 * The sort keys can change every time [signal@Sit.Sorter::changed]
 * is emitted. When the keys change, you should redo all comparisons
 * with the new keys.
 *
 * When [method@Sit.SortKeys.is_compatible] for the old and new keys
 * returns %TRUE, you can reuse keys you generated previously.
 *
 * Returns: (transfer full): the sort keys to sort with
 */
SitSortKeys *
sit_sorter_get_keys (SitSorter *self)
{
  SitSorterPrivate *priv = sit_sorter_get_instance_private (self);
  SitDefaultSortKeys *fallback;

  g_return_val_if_fail (SIT_IS_SORTER (self), NULL);

  if (priv->keys)
    return sit_sort_keys_ref (priv->keys);

  fallback = sit_sort_keys_new (SitDefaultSortKeys, &SIT_DEFAULT_SORT_KEYS_CLASS, sizeof (gpointer), G_ALIGNOF (gpointer));
  fallback->sorter = g_object_ref (self);

  return (SitSortKeys *) fallback;
}

/**
 * sit_sorter_changed:
 * @self: a `SitSorter`
 * @change: How the sorter changed
 *
 * Notifies all users of the sorter that it has changed.
 *
 * This emits the [signal@Sit.Sorter::changed] signal. Users
 * of the sorter should then update the sort order via
 * [method@Sit.Sorter.compare].
 *
 * Depending on the @change parameter, it may be possible to
 * update the sort order without a full resorting. Refer to
 * the [enum@Sit.SorterChange] documentation for details.
 *
 * This function is intended for implementers of `SitSorter`
 * subclasses and should not be called from other functions.
 */
void
sit_sorter_changed (SitSorter       *self,
                    SitSorterChange  change)
{
  g_return_if_fail (SIT_IS_SORTER (self));

  g_signal_emit (self, signals[CHANGED], 0, change);
}

/*<private>
 * sit_sorter_changed_with_keys:
 * @self: a `SitSorter`
 * @change: How the sorter changed
 * @keys: (not nullable) (transfer full): New keys to use
 *
 * Updates the sorter's keys to @keys and then calls sit_sorter_changed().
 *
 * If you do not want to update the keys, call that function instead.
 *
 * This function should also be called in your_sorter_init() to initialize
 * the keys to use with your sorter.
 */
void
sit_sorter_changed_with_keys (SitSorter       *self,
                              SitSorterChange  change,
                              SitSortKeys     *keys)
{
  SitSorterPrivate *priv = sit_sorter_get_instance_private (self);

  g_return_if_fail (SIT_IS_SORTER (self));
  g_return_if_fail (keys != NULL);

  g_clear_pointer (&priv->keys, sit_sort_keys_unref);
  priv->keys = keys;

  sit_sorter_changed (self, change);
}

/* See the comment in sitenums.h as to why we need to play
 * games with the introspection scanner for static inline
 * functions
 */
#ifdef __GI_SCANNER__
/**
 * sit_ordering_from_cmpfunc: (skip)
 * @cmpfunc_result: Result of a comparison function
 *
 * Converts the result of a `GCompareFunc` like strcmp() to a
 * `SitOrdering` value.
 *
 * Returns: the corresponding `SitOrdering`
 *
 * Since: 4.2
 **/
SitOrdering
sit_ordering_from_cmpfunc (int cmpfunc_result)
{
  return (SitOrdering) ((cmpfunc_result > 0) - (cmpfunc_result < 0));
}
#endif
