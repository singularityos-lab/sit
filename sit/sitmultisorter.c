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

#include "sitmultisorter.h"

#include "sitbuildable.h"
#include "sitsorterprivate.h"
#include "sittypebuiltins.h"

#define SIT_ARRAY_TYPE_NAME SitSorters
#define SIT_ARRAY_NAME sit_sorters
#define SIT_ARRAY_ELEMENT_TYPE SitSorter *
#define SIT_ARRAY_FREE_FUNC g_object_unref

#include "sit/display/sitarrayimpl.c"

/**
 * SitMultiSorter:
 *
 * Combines multiple sorters by trying them in turn.
 *
 * If the first sorter compares two items as equal,
 * the second is tried next, and so on.
 */
struct _SitMultiSorter
{
  SitSorter parent_instance;

  SitSorters sorters;
};

typedef struct _SitMultiSortKey SitMultiSortKey;
typedef struct _SitMultiSortKeys SitMultiSortKeys;

struct _SitMultiSortKey
{
  gsize offset;
  SitSortKeys *keys;
};

struct _SitMultiSortKeys
{
  SitSortKeys parent_keys;

  guint n_keys;
  SitMultiSortKey keys[];
};

enum {
  PROP_0,
  PROP_ITEM_TYPE,
  PROP_N_ITEMS,

  N_PROPS
};

static GParamSpec *properties[N_PROPS] = { NULL, };

static void
sit_multi_sort_keys_free (SitSortKeys *keys)
{
  SitMultiSortKeys *self = (SitMultiSortKeys *) keys;
  gsize i;

  for (i = 0; i < self->n_keys; i++)
    sit_sort_keys_unref (self->keys[i].keys);

  g_free (self);
}

static int
sit_multi_sort_keys_compare (gconstpointer a,
                             gconstpointer b,
                             gpointer      data)
{
  SitMultiSortKeys *self = (SitMultiSortKeys *) data;
  gsize i;

  for (i = 0; i < self->n_keys; i++)
    {
      SitOrdering result = sit_sort_keys_compare (self->keys[i].keys,
                                                  ((const char *) a) + self->keys[i].offset,
                                                  ((const char *) b) + self->keys[i].offset);
      if (result != SIT_ORDERING_EQUAL)
        return result;
    }

  return SIT_ORDERING_EQUAL;
}

static gboolean
sit_multi_sort_keys_is_compatible (SitSortKeys *keys,
                                   SitSortKeys *other)
{
  SitMultiSortKeys *self = (SitMultiSortKeys *) keys;
  SitMultiSortKeys *compare = (SitMultiSortKeys *) other;
  gsize i;

  if (keys->klass != other->klass)
    return FALSE;

  if (self->n_keys != compare->n_keys)
    return FALSE;

  for (i = 0; i < self->n_keys; i++)
    {
      if (!sit_sort_keys_is_compatible (self->keys[i].keys, compare->keys[i].keys))
        return FALSE;
    }

  return TRUE;
}

static void
sit_multi_sort_keys_init_key (SitSortKeys *keys,
                              gpointer     item,
                              gpointer     key_memory)
{
  SitMultiSortKeys *self = (SitMultiSortKeys *) keys;
  char *key = (char *) key_memory;
  gsize i;

  for (i = 0; i < self->n_keys; i++)
    sit_sort_keys_init_key (self->keys[i].keys, item, key + self->keys[i].offset);
}

static void
sit_multi_sort_keys_clear_key (SitSortKeys *keys,
                               gpointer     key_memory)
{
  SitMultiSortKeys *self = (SitMultiSortKeys *) keys;
  char *key = (char *) key_memory;
  gsize i;

  for (i = 0; i < self->n_keys; i++)
    sit_sort_keys_clear_key (self->keys[i].keys, key + self->keys[i].offset);
}

static const SitSortKeysClass SIT_MULTI_SORT_KEYS_CLASS =
{
  sit_multi_sort_keys_free,
  sit_multi_sort_keys_compare,
  sit_multi_sort_keys_is_compatible,
  sit_multi_sort_keys_init_key,
  sit_multi_sort_keys_clear_key,
};

static SitSortKeys *
sit_multi_sort_keys_new (SitMultiSorter *self)
{
  SitMultiSortKeys *result;
  SitSortKeys *keys;
  gsize i;

  if (sit_sorters_get_size (&self->sorters) == 0)
    return sit_sort_keys_new_equal ();
  else if (sit_sorters_get_size (&self->sorters) == 1)
    return sit_sorter_get_keys (sit_sorters_get (&self->sorters, 0));

  keys = sit_sort_keys_alloc (&SIT_MULTI_SORT_KEYS_CLASS,
                              sizeof (SitMultiSortKeys) + sit_sorters_get_size (&self->sorters) * sizeof (SitMultiSortKey),
                              0, 1);
  result = (SitMultiSortKeys *) keys;

  result->n_keys = sit_sorters_get_size (&self->sorters);
  keys->threadsafe = TRUE;
  for (i = 0; i < result->n_keys; i++)
    {
      result->keys[i].keys = sit_sorter_get_keys (sit_sorters_get (&self->sorters, i));
      keys->threadsafe &= sit_sort_keys_is_threadsafe (result->keys[i].keys);
      result->keys[i].offset = SIT_SORT_KEYS_ALIGN (keys->key_size, sit_sort_keys_get_key_align (result->keys[i].keys));
      keys->key_size = result->keys[i].offset + SIT_SORT_KEYS_ALIGN (sit_sort_keys_get_key_size (result->keys[i].keys),
                                                                     sit_sort_keys_get_key_align (result->keys[i].keys));
      keys->key_align = MAX (keys->key_align, sit_sort_keys_get_key_align (result->keys[i].keys));
    }

  return keys;
}

static GType
sit_multi_sorter_get_item_type (GListModel *list)
{
  return SIT_TYPE_SORTER;
}

static guint
sit_multi_sorter_get_n_items (GListModel *list)
{
  SitMultiSorter *self = SIT_MULTI_SORTER (list);

  return sit_sorters_get_size (&self->sorters);
}

static gpointer
sit_multi_sorter_get_item (GListModel *list,
                           guint       position)
{
  SitMultiSorter *self = SIT_MULTI_SORTER (list);

  if (position < sit_sorters_get_size (&self->sorters))
    return g_object_ref (sit_sorters_get (&self->sorters, position));
  else
    return NULL;
}

static void
sit_multi_sorter_list_model_init (GListModelInterface *iface)
{
  iface->get_item_type = sit_multi_sorter_get_item_type;
  iface->get_n_items = sit_multi_sorter_get_n_items;
  iface->get_item = sit_multi_sorter_get_item;
}

static SitBuildableIface *parent_buildable_iface;

static void
sit_multi_sorter_buildable_add_child (SitBuildable *buildable,
                                      SitBuilder   *builder,
                                      GObject      *child,
                                      const char   *type)
{
  if (SIT_IS_SORTER (child))
    sit_multi_sorter_append (SIT_MULTI_SORTER (buildable), g_object_ref (SIT_SORTER (child)));
  else
    parent_buildable_iface->add_child (buildable, builder, child, type);
}

static void
sit_multi_sorter_buildable_init (SitBuildableIface *iface)
{
  parent_buildable_iface = g_type_interface_peek_parent (iface);

  iface->add_child = sit_multi_sorter_buildable_add_child;
}

G_DEFINE_TYPE_WITH_CODE (SitMultiSorter, sit_multi_sorter, SIT_TYPE_SORTER,
                         G_IMPLEMENT_INTERFACE (G_TYPE_LIST_MODEL, sit_multi_sorter_list_model_init)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_BUILDABLE, sit_multi_sorter_buildable_init))

static SitOrdering
sit_multi_sorter_compare (SitSorter *sorter,
                          gpointer   item1,
                          gpointer   item2)
{
  SitMultiSorter *self = SIT_MULTI_SORTER (sorter);
  SitOrdering result = SIT_ORDERING_EQUAL;
  guint i;

  for (i = 0; i < sit_sorters_get_size (&self->sorters); i++)
    {
      SitSorter *child = sit_sorters_get (&self->sorters, i);

      result = sit_sorter_compare (child, item1, item2);
      if (result != SIT_ORDERING_EQUAL)
        break;
    }

  return result;
}

static SitSorterOrder
sit_multi_sorter_get_order (SitSorter *sorter)
{
  SitMultiSorter *self = SIT_MULTI_SORTER (sorter);
  SitSorterOrder result = SIT_SORTER_ORDER_NONE;
  guint i;

  for (i = 0; i < sit_sorters_get_size (&self->sorters); i++)
    {
      SitSorter *child = sit_sorters_get (&self->sorters, i);
      SitSorterOrder child_order;

      child_order = sit_sorter_get_order (child);
      switch (child_order)
        {
          case SIT_SORTER_ORDER_PARTIAL:
            result = SIT_SORTER_ORDER_PARTIAL;
            break;
          case SIT_SORTER_ORDER_NONE:
            break;
          case SIT_SORTER_ORDER_TOTAL:
            return SIT_SORTER_ORDER_TOTAL;
          default:
            g_assert_not_reached ();
            break;
        }
    }

  return result;
}

static void
sit_multi_sorter_changed_cb (SitSorter       *sorter,
                             SitSorterChange  change,
                             SitMultiSorter  *self)
{
  /* Using an enum on purpose, so gcc complains about this case if
   * new values are added to the enum
   */
  switch (change)
  {
    case SIT_SORTER_CHANGE_INVERTED:
      /* This could do a lot better with change handling, in particular in
       * cases where self->n_sorters == 1 or if sorter == self->sorters[0]
       */
      change = SIT_SORTER_CHANGE_DIFFERENT;
      break;

    case SIT_SORTER_CHANGE_DIFFERENT:
    case SIT_SORTER_CHANGE_LESS_STRICT:
    case SIT_SORTER_CHANGE_MORE_STRICT:
      break;

    default:
      g_assert_not_reached ();
      change = SIT_SORTER_CHANGE_DIFFERENT;
  }
  sit_sorter_changed_with_keys (SIT_SORTER (self),
                                change,
                                sit_multi_sort_keys_new (self));
}

static void
sit_multi_sorter_get_property (GObject    *object,
                               guint       prop_id,
                               GValue     *value,
                               GParamSpec *pspec)
{
  SitMultiSorter *self = SIT_MULTI_SORTER (object);

  switch (prop_id)
    {
    case PROP_ITEM_TYPE:
      g_value_set_gtype (value, SIT_TYPE_SORTER);
      break;

    case PROP_N_ITEMS:
      g_value_set_uint (value, sit_sorters_get_size (&self->sorters));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_multi_sorter_dispose (GObject *object)
{
  SitMultiSorter *self = SIT_MULTI_SORTER (object);
  guint i;

  for (i = 0; i < sit_sorters_get_size (&self->sorters); i++)
    {
      SitSorter *sorter = sit_sorters_get (&self->sorters, i);
      g_signal_handlers_disconnect_by_func (sorter, sit_multi_sorter_changed_cb, self);
    }
  sit_sorters_clear (&self->sorters);

  G_OBJECT_CLASS (sit_multi_sorter_parent_class)->dispose (object);
}

static void
sit_multi_sorter_class_init (SitMultiSorterClass *class)
{
  SitSorterClass *sorter_class = SIT_SORTER_CLASS (class);
  GObjectClass *object_class = G_OBJECT_CLASS (class);

  sorter_class->compare = sit_multi_sorter_compare;
  sorter_class->get_order = sit_multi_sorter_get_order;

  object_class->get_property = sit_multi_sorter_get_property;
  object_class->dispose = sit_multi_sorter_dispose;

  /**
   * SitMultiSorter:item-type:
   *
   * The type of items. See [method@Gio.ListModel.get_item_type].
   *
   * Since: 4.8
   **/
  properties[PROP_ITEM_TYPE] =
    g_param_spec_gtype ("item-type", NULL, NULL,
                        SIT_TYPE_SORTER,
                        G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

  /**
   * SitMultiSorter:n-items:
   *
   * The number of items. See [method@Gio.ListModel.get_n_items].
   *
   * Since: 4.8
   **/
  properties[PROP_N_ITEMS] =
    g_param_spec_uint ("n-items", NULL, NULL,
                       0, G_MAXUINT, 0,
                       G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

  g_object_class_install_properties (object_class, N_PROPS, properties);
}

static void
sit_multi_sorter_init (SitMultiSorter *self)
{
  sit_sorters_init (&self->sorters);

  sit_sorter_changed_with_keys (SIT_SORTER (self),
                                SIT_SORTER_CHANGE_DIFFERENT,
                                sit_multi_sort_keys_new (self));
}

/**
 * sit_multi_sorter_new:
 *
 * Creates a new multi sorter.
 *
 * This sorter compares items by trying each of the sorters
 * in turn, until one returns non-zero. In particular, if
 * no sorter has been added to it, it will always compare
 * items as equal.
 *
 * Returns: a new `SitMultiSorter`
 */
SitMultiSorter *
sit_multi_sorter_new (void)
{
  return g_object_new (SIT_TYPE_MULTI_SORTER, NULL);
}

/**
 * sit_multi_sorter_append:
 * @self: a `SitMultiSorter`
 * @sorter: (transfer full): a sorter to add
 *
 * Add @sorter to @self to use for sorting at the end.
 *
 * @self will consult all existing sorters before it will
 * sort with the given @sorter.
 */
void
sit_multi_sorter_append (SitMultiSorter *self,
                         SitSorter      *sorter)
{
  g_return_if_fail (SIT_IS_MULTI_SORTER (self));
  g_return_if_fail (SIT_IS_SORTER (sorter));

  g_signal_connect (sorter, "changed", G_CALLBACK (sit_multi_sorter_changed_cb), self);
  sit_sorters_append (&self->sorters, sorter);
  g_list_model_items_changed (G_LIST_MODEL (self), sit_sorters_get_size (&self->sorters) - 1, 0, 1);
  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_N_ITEMS]);

  sit_sorter_changed_with_keys (SIT_SORTER (self),
                                SIT_SORTER_CHANGE_MORE_STRICT,
                                sit_multi_sort_keys_new (self));
}

/**
 * sit_multi_sorter_remove:
 * @self: a `SitMultiSorter`
 * @position: position of sorter to remove
 *
 * Removes the sorter at the given @position from the list of sorter
 * used by @self.
 *
 * If @position is larger than the number of sorters, nothing happens.
 */
void
sit_multi_sorter_remove (SitMultiSorter *self,
                         guint           position)
{
  guint length;
  SitSorter *sorter;

  g_return_if_fail (SIT_IS_MULTI_SORTER (self));

  length = sit_sorters_get_size (&self->sorters);
  if (position >= length)
    return;

  sorter = sit_sorters_get (&self->sorters, position);
  g_signal_handlers_disconnect_by_func (sorter, sit_multi_sorter_changed_cb, self);
  sit_sorters_splice (&self->sorters, position, 1, FALSE, NULL, 0);
  g_list_model_items_changed (G_LIST_MODEL (self), position, 1, 0);
  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_N_ITEMS]);

  sit_sorter_changed_with_keys (SIT_SORTER (self),
                                SIT_SORTER_CHANGE_LESS_STRICT,
                                sit_multi_sort_keys_new (self));
}
