/*
 * Copyright © 2019 Benjamin Otte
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

#include "config.h"

#include "sitmultifilter.h"

#include "sitfilterprivate.h"
#include "sitbuildable.h"
#include "sittypebuiltins.h"

#define SIT_ARRAY_TYPE_NAME SitFilters
#define SIT_ARRAY_NAME sit_filters
#define SIT_ARRAY_ELEMENT_TYPE SitFilter *
#define SIT_ARRAY_FREE_FUNC g_object_unref

#include "sit/display/sitarrayimpl.c"

/*** MULTI FILTER ***/

/**
 * SitMultiFilter:
 *
 * Base class for filters that combine multiple filters.
 */

/**
 * SitAnyFilter:
 *
 * Matches an item when at least one of its filters matches.
 *
 * To add filters to a `SitAnyFilter`, use [method@Sit.MultiFilter.append].
 */

/**
 * SitEveryFilter:
 *
 * Matches an item when each of its filters matches.
 *
 * To add filters to a `SitEveryFilter`, use [method@Sit.MultiFilter.append].
 */

struct _SitMultiFilter
{
  SitFilter parent_instance;

  SitFilters filters;
};

struct _SitMultiFilterClass
{
  SitFilterClass parent_class;

  SitFilterChange addition_change;
  SitFilterChange removal_change;
};

enum {
  PROP_0,
  PROP_ITEM_TYPE,
  PROP_N_ITEMS,

  N_PROPS
};

static GParamSpec *properties[N_PROPS] = { NULL, };

static GType
sit_multi_filter_get_item_type (GListModel *list)
{
  return SIT_TYPE_FILTER;
}

static guint
sit_multi_filter_get_n_items (GListModel *list)
{
  SitMultiFilter *self = SIT_MULTI_FILTER (list);

  return sit_filters_get_size (&self->filters);
}

static gpointer
sit_multi_filter_get_item (GListModel *list,
                           guint       position)
{
  SitMultiFilter *self = SIT_MULTI_FILTER (list);

  if (position < sit_filters_get_size (&self->filters))
    return g_object_ref (sit_filters_get (&self->filters, position));
  else
    return NULL;
}

static void
sit_multi_filter_list_model_init (GListModelInterface *iface)
{
  iface->get_item_type = sit_multi_filter_get_item_type;
  iface->get_n_items = sit_multi_filter_get_n_items;
  iface->get_item = sit_multi_filter_get_item;
}

static SitBuildableIface *parent_buildable_iface;

static void
sit_multi_filter_buildable_add_child (SitBuildable *buildable,
                                      SitBuilder   *builder,
                                      GObject      *child,
                                      const char   *type)
{
  if (SIT_IS_FILTER (child))
    sit_multi_filter_append (SIT_MULTI_FILTER (buildable), g_object_ref (SIT_FILTER (child)));
  else
    parent_buildable_iface->add_child (buildable, builder, child, type);
}

static void
sit_multi_filter_buildable_init (SitBuildableIface *iface)
{
  parent_buildable_iface = g_type_interface_peek_parent (iface);

  iface->add_child = sit_multi_filter_buildable_add_child;
}

G_DEFINE_ABSTRACT_TYPE_WITH_CODE (SitMultiFilter, sit_multi_filter, SIT_TYPE_FILTER,
                                  G_IMPLEMENT_INTERFACE (G_TYPE_LIST_MODEL, sit_multi_filter_list_model_init)
                                  G_IMPLEMENT_INTERFACE (SIT_TYPE_BUILDABLE, sit_multi_filter_buildable_init))

static void
sit_multi_filter_changed_cb (SitFilter       *filter,
                             SitFilterChange  change,
                             SitMultiFilter  *self)
{
  sit_filter_changed (SIT_FILTER (self), change);
}

static void
sit_multi_filter_get_property (GObject    *object,
                               guint       prop_id,
                               GValue     *value,
                               GParamSpec *pspec)
{
  SitMultiFilter *self = SIT_MULTI_FILTER (object);

  switch (prop_id)
    {
    case PROP_ITEM_TYPE:
      g_value_set_gtype (value, SIT_TYPE_FILTER);
      break;

    case PROP_N_ITEMS:
      g_value_set_uint (value, sit_filters_get_size (&self->filters));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_multi_filter_dispose (GObject *object)
{
  SitMultiFilter *self = SIT_MULTI_FILTER (object);
  guint i;

  for (i = 0; i < sit_filters_get_size (&self->filters); i++)
    {
      SitFilter *filter = sit_filters_get (&self->filters, i);
      g_signal_handlers_disconnect_by_func (filter, sit_multi_filter_changed_cb, self);
    }

  sit_filters_clear (&self->filters);

  G_OBJECT_CLASS (sit_multi_filter_parent_class)->dispose (object);
}

typedef struct _MultiFilterWatchData {
  GHashTable *filter_to_watch;
  SitFilterWatchCallback callback;

  gpointer user_data;
  GDestroyNotify destroy;
} MultiFilterWatchData;

static void
multi_filter_watch_cb (gpointer item,
                       gpointer user_data)
{
  MultiFilterWatchData *data = (MultiFilterWatchData *) user_data;
  data->callback (item, data->user_data);
}

static gpointer
sit_multi_filter_watch (SitFilter              *filter,
                        gpointer                item,
                        SitFilterWatchCallback  callback,
                        gpointer                user_data,
                        GDestroyNotify          destroy)
{
  MultiFilterWatchData *data;
  SitMultiFilter *self;

  self = SIT_MULTI_FILTER (filter);

  data = g_new0 (MultiFilterWatchData, 1);
  data->callback = callback;
  data->user_data = user_data;
  data->destroy = destroy;

  data->filter_to_watch = g_hash_table_new (g_direct_hash, g_direct_equal);
  for (size_t i = 0; i < sit_filters_get_size (&self->filters); i++)
    {
      SitFilter *child = sit_filters_get (&self->filters, i);

      g_hash_table_insert (data->filter_to_watch,
                           child,
                           sit_filter_watch (child, item,
                                             multi_filter_watch_cb,
                                             data,
                                             NULL));
    }

  return g_steal_pointer (&data);
}

static void
sit_multi_filter_unwatch (SitFilter *filter,
                          gpointer   watch)
{
  MultiFilterWatchData *data = (MultiFilterWatchData *) watch;
  GHashTableIter iter;
  gpointer child_filter;
  gpointer child_watch;

  g_assert (data->filter_to_watch != NULL);

  g_hash_table_iter_init (&iter, data->filter_to_watch);
  while (g_hash_table_iter_next (&iter, &child_filter, &child_watch) && child_watch)
    sit_filter_unwatch (child_filter, child_watch);

  g_clear_pointer (&data->filter_to_watch, g_hash_table_destroy);
  g_free (data);
}

static void
sit_multi_filter_class_init (SitMultiFilterClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);
  SitFilterClassPrivate *filter_class_priv = G_TYPE_CLASS_GET_PRIVATE (class, SIT_TYPE_FILTER, SitFilterClassPrivate);

  object_class->get_property = sit_multi_filter_get_property;
  object_class->dispose = sit_multi_filter_dispose;

  filter_class_priv->watch = sit_multi_filter_watch;
  filter_class_priv->unwatch = sit_multi_filter_unwatch;

  /**
   * SitMultiFilter:item-type:
   *
   * The type of items.
   *
   * See [method@Gio.ListModel.get_item_type].
   *
   * Since: 4.8
   */
  properties[PROP_ITEM_TYPE] =
    g_param_spec_gtype ("item-type", NULL, NULL,
                        SIT_TYPE_FILTER,
                        G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

  /**
   * SitMultiFilter:n-items:
   *
   * The number of items.
   *
   * See [method@Gio.ListModel.get_n_items].
   *
   * Since: 4.8
   */
  properties[PROP_N_ITEMS] =
    g_param_spec_uint ("n-items", NULL, NULL,
                       0, G_MAXUINT, 0,
                       G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

  g_object_class_install_properties (object_class, N_PROPS, properties);
}

static void
sit_multi_filter_init (SitMultiFilter *self)
{
  sit_filters_init (&self->filters);
}

/**
 * sit_multi_filter_append:
 * @self: a multi filter
 * @filter: (transfer full): a filter to add
 *
 * Adds a filter.
 */
void
sit_multi_filter_append (SitMultiFilter *self,
                         SitFilter    *filter)
{
  g_return_if_fail (SIT_IS_MULTI_FILTER (self));
  g_return_if_fail (SIT_IS_FILTER (filter));

  g_signal_connect (filter, "changed", G_CALLBACK (sit_multi_filter_changed_cb), self);
  sit_filters_append (&self->filters, filter);
  g_list_model_items_changed (G_LIST_MODEL (self), sit_filters_get_size (&self->filters) - 1, 0, 1);
  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_N_ITEMS]);

  sit_filter_changed (SIT_FILTER (self),
                      SIT_MULTI_FILTER_GET_CLASS (self)->addition_change);
}

/**
 * sit_multi_filter_remove:
 * @self: a multi filter
 * @position: position of filter to remove
 *
 * Removes a filter.
 *
 * If @position is larger than the number of filters,
 * nothing happens.
 **/
void
sit_multi_filter_remove (SitMultiFilter *self,
                         guint           position)
{
  guint length;
  SitFilter *filter;

  length = sit_filters_get_size (&self->filters);
  if (position >= length)
    return;

  filter = sit_filters_get (&self->filters, position);
  g_signal_handlers_disconnect_by_func (filter, sit_multi_filter_changed_cb, self);
  sit_filters_splice (&self->filters, position, 1, FALSE, NULL, 0);
  g_list_model_items_changed (G_LIST_MODEL (self), position, 1, 0);
  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_N_ITEMS]);

  sit_filter_changed (SIT_FILTER (self),
                      SIT_MULTI_FILTER_GET_CLASS (self)->removal_change);
}

/*** ANY FILTER ***/

struct _SitAnyFilter
{
  SitMultiFilter parent_instance;
};

struct _SitAnyFilterClass
{
  SitMultiFilterClass parent_class;
};

G_DEFINE_TYPE (SitAnyFilter, sit_any_filter, SIT_TYPE_MULTI_FILTER)

static gboolean
sit_any_filter_match (SitFilter *filter,
                      gpointer   item)
{
  SitMultiFilter *self = SIT_MULTI_FILTER (filter);
  guint i;

  for (i = 0; i < sit_filters_get_size (&self->filters); i++)
    {
      SitFilter *child = sit_filters_get (&self->filters, i);

      if (sit_filter_match (child, item))
        return TRUE;
    }

  return FALSE;
}

static SitFilterMatch
sit_any_filter_get_strictness (SitFilter *filter)
{
  SitMultiFilter *self = SIT_MULTI_FILTER (filter);
  guint i;
  SitFilterMatch result = SIT_FILTER_MATCH_NONE;

  for (i = 0; i < sit_filters_get_size (&self->filters); i++)
    {
      SitFilter *child = sit_filters_get (&self->filters, i);

      switch (sit_filter_get_strictness (child))
      {
        case SIT_FILTER_MATCH_SOME:
          result = SIT_FILTER_MATCH_SOME;
          break;
        case SIT_FILTER_MATCH_NONE:
          break;
        case SIT_FILTER_MATCH_ALL:
          return SIT_FILTER_MATCH_ALL;
        default:
          g_return_val_if_reached (SIT_FILTER_MATCH_NONE);
          break;
      }
    }

  return result;
}

static void
sit_any_filter_class_init (SitAnyFilterClass *class)
{
  SitMultiFilterClass *multi_filter_class = SIT_MULTI_FILTER_CLASS (class);
  SitFilterClass *filter_class = SIT_FILTER_CLASS (class);

  multi_filter_class->addition_change = SIT_FILTER_CHANGE_LESS_STRICT_REWATCH;
  multi_filter_class->removal_change = SIT_FILTER_CHANGE_MORE_STRICT_REWATCH;

  filter_class->match = sit_any_filter_match;
  filter_class->get_strictness = sit_any_filter_get_strictness;
}

static void
sit_any_filter_init (SitAnyFilter *self)
{
}

/**
 * sit_any_filter_new:
 *
 * Creates a new empty "any" filter.
 *
 * Use [method@Sit.MultiFilter.append] to add filters to it.
 *
 * This filter matches an item if any of the filters added to it
 * matches the item. In particular, this means that if no filter
 * has been added to it, the filter matches no item.
 *
 * Returns: a new `SitAnyFilter`
 */
SitAnyFilter *
sit_any_filter_new (void)
{
  return g_object_new (SIT_TYPE_ANY_FILTER, NULL);
}

/*** EVERY FILTER ***/

struct _SitEveryFilter
{
  SitMultiFilter parent_instance;
};

struct _SitEveryFilterClass
{
  SitMultiFilterClass parent_class;
};

G_DEFINE_TYPE (SitEveryFilter, sit_every_filter, SIT_TYPE_MULTI_FILTER)

static gboolean
sit_every_filter_match (SitFilter *filter,
                        gpointer   item)
{
  SitMultiFilter *self = SIT_MULTI_FILTER (filter);
  guint i;

  for (i = 0; i < sit_filters_get_size (&self->filters); i++)
    {
      SitFilter *child = sit_filters_get (&self->filters, i);

      if (!sit_filter_match (child, item))
        return FALSE;
    }

  return TRUE;
}

static SitFilterMatch
sit_every_filter_get_strictness (SitFilter *filter)
{
  SitMultiFilter *self = SIT_MULTI_FILTER (filter);
  guint i;
  SitFilterMatch result = SIT_FILTER_MATCH_ALL;

  for (i = 0; i < sit_filters_get_size (&self->filters); i++)
    {
      SitFilter *child = sit_filters_get (&self->filters, i);

      switch (sit_filter_get_strictness (child))
      {
        case SIT_FILTER_MATCH_SOME:
          result = SIT_FILTER_MATCH_SOME;
          break;
        case SIT_FILTER_MATCH_NONE:
          return SIT_FILTER_MATCH_NONE;
        case SIT_FILTER_MATCH_ALL:
          break;
        default:
          g_return_val_if_reached (SIT_FILTER_MATCH_NONE);
          break;
      }
    }

  return result;
}

static void
sit_every_filter_class_init (SitEveryFilterClass *class)
{
  SitMultiFilterClass *multi_filter_class = SIT_MULTI_FILTER_CLASS (class);
  SitFilterClass *filter_class = SIT_FILTER_CLASS (class);

  multi_filter_class->addition_change = SIT_FILTER_CHANGE_MORE_STRICT_REWATCH;
  multi_filter_class->removal_change = SIT_FILTER_CHANGE_LESS_STRICT_REWATCH;

  filter_class->match = sit_every_filter_match;
  filter_class->get_strictness = sit_every_filter_get_strictness;
}

static void
sit_every_filter_init (SitEveryFilter *self)
{
}

/**
 * sit_every_filter_new:
 *
 * Creates a new empty "every" filter.
 *
 * Use [method@Sit.MultiFilter.append] to add filters to it.
 *
 * This filter matches an item if each of the filters added to it
 * matches the item. In particular, this means that if no filter
 * has been added to it, the filter matches every item.
 *
 * Returns: a new `SitEveryFilter`
 */
SitEveryFilter *
sit_every_filter_new (void)
{
  return g_object_new (SIT_TYPE_EVERY_FILTER, NULL);
}

