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

#include "sitfilterprivate.h"

#include "sittypebuiltins.h"
#include "sitprivate.h"

/**
 * SitFilter:
 *
 * Describes the filtering to be performed by a [class@Sit.FilterListModel].
 *
 * The model will use the filter to determine if it should include items
 * or not by calling [method@Sit.Filter.match] for each item and only
 * keeping the ones that the function returns true for.
 *
 * Filters may change what items they match through their lifetime. In that
 * case, they will emit the [signal@Sit.Filter::changed] signal to notify
 * that previous filter results are no longer valid and that items should
 * be checked again via [method@Sit.Filter.match].
 *
 * SIT provides various pre-made filter implementations for common filtering
 * operations. These filters often include properties that can be linked to
 * various widgets to easily allow searches.
 *
 * However, in particular for large lists or complex search methods, it is
 * also possible to subclass `SitFilter` and provide one's own filter.
 */

enum {
  CHANGED,
  LAST_SIGNAL
};

G_DEFINE_TYPE_WITH_CODE (SitFilter, sit_filter, G_TYPE_OBJECT,
                         g_type_add_class_private (g_define_type_id, sizeof (SitFilterClassPrivate)))

static guint signals[LAST_SIGNAL] = { 0 };

typedef struct _ExpressionWatchData {
  SitExpression *expression;
  gpointer item;

  SitExpressionWatch *watch;
  SitFilterWatchCallback callback;

  gpointer user_data;
  GDestroyNotify destroy;
} ExpressionWatchData;

static void
expression_watch_cb (gpointer user_data)
{
  ExpressionWatchData *data = (ExpressionWatchData *) user_data;
  data->callback (data->item, data->user_data);
}

static gpointer
sit_filter_default_watch (SitFilter              *self,
                          gpointer                item,
                          SitFilterWatchCallback  callback,
                          gpointer                user_data,
                          GDestroyNotify          destroy)
{
  GParamSpec *pspec;

  pspec = g_object_class_find_property (G_OBJECT_GET_CLASS (self), "expression");
  if (pspec && g_type_is_a (pspec->value_type, SIT_TYPE_EXPRESSION))
    {
      ExpressionWatchData *data;
      SitExpression *expression;

      g_object_get (self, "expression", &expression, NULL);

      data = g_new0 (ExpressionWatchData, 1);
      data->item = item;
      data->callback = callback;
      data->user_data = user_data;
      data->destroy = destroy;
      data->watch = sit_expression_watch (expression,
                                          item,
                                          expression_watch_cb,
                                          data,
                                          NULL);

      sit_expression_unref (expression);

      return g_steal_pointer (&data);
    }

  return NULL;
}

static void
sit_filter_default_unwatch (SitFilter *filter,
                            gpointer   watch)
{
  ExpressionWatchData *data = (ExpressionWatchData *) watch;
  g_clear_pointer (&data->watch, sit_expression_watch_unwatch);
  g_free (data);
}

static gboolean
sit_filter_default_match (SitFilter *self,
                          gpointer   item)
{
  g_critical ("Filter of type '%s' does not implement SitFilter::match", G_OBJECT_TYPE_NAME (self));

  return FALSE;
}

static SitFilterMatch
sit_filter_default_get_strictness (SitFilter *self)
{
  return SIT_FILTER_MATCH_SOME;
}

static void
sit_filter_class_init (SitFilterClass *class)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (class);
  SitFilterClassPrivate *filter_private_class = G_TYPE_CLASS_GET_PRIVATE (class, SIT_TYPE_FILTER, SitFilterClassPrivate);

  class->match = sit_filter_default_match;
  class->get_strictness = sit_filter_default_get_strictness;

  filter_private_class->watch = sit_filter_default_watch;
  filter_private_class->unwatch = sit_filter_default_unwatch;

  /**
   * SitFilter::changed:
   * @self: the filter
   * @change: how the filter changed
   *
   * Emitted whenever the filter changed.
   *
   * Users of the filter should then check items again via
   * [method@Sit.Filter.match].
   *
   * `SitFilterListModel` handles this signal automatically.
   *
   * Depending on the @change parameter, not all items need
   * to be checked, but only some. Refer to the [enum@Sit.FilterChange]
   * documentation for details.
   */
  signals[CHANGED] =
    g_signal_new (I_("changed"),
                  G_TYPE_FROM_CLASS (gobject_class),
                  G_SIGNAL_RUN_LAST,
                  0,
                  NULL, NULL,
                  g_cclosure_marshal_VOID__ENUM,
                  G_TYPE_NONE, 1,
                  SIT_TYPE_FILTER_CHANGE);
  g_signal_set_va_marshaller (signals[CHANGED],
                              G_TYPE_FROM_CLASS (gobject_class),
                              g_cclosure_marshal_VOID__ENUMv);
}

static void
sit_filter_init (SitFilter *self)
{
}

/**
 * sit_filter_match:
 * @self: a filter
 * @item: (type GObject) (transfer none): The item to check
 *
 * Checks if the given @item is matched by the filter or not.
 *
 * Returns: true if the filter matches the item
 */
gboolean
sit_filter_match (SitFilter *self,
                  gpointer   item)
{
  g_return_val_if_fail (SIT_IS_FILTER (self), FALSE);
  g_return_val_if_fail (item != NULL, FALSE);

  return SIT_FILTER_GET_CLASS (self)->match (self, item);
}

/**
 * sit_filter_get_strictness:
 * @self: a filter
 *
 * Gets the known strictness of a filter.
 *
 * If the strictness is not known, [enum@Sit.FilterMatch.some] is returned.
 *
 * This value may change after emission of the [signal@Sit.Filter::changed]
 * signal.
 *
 * This function is meant purely for optimization purposes. Filters can
 * choose to omit implementing it, but `SitFilterListModel` uses it.
 *
 * Returns: the strictness of @self
 */
SitFilterMatch
sit_filter_get_strictness (SitFilter *self)
{
  g_return_val_if_fail (SIT_IS_FILTER (self), SIT_FILTER_MATCH_SOME);

  return SIT_FILTER_GET_CLASS (self)->get_strictness (self);
}

/**
 * sit_filter_changed:
 * @self: a filter
 * @change: how the filter changed
 *
 * Notifies all users of the filter that it has changed.
 *
 * This emits the [signal@Sit.Filter::changed] signal. Users
 * of the filter should then check items again via
 * [method@Sit.Filter.match].
 *
 * Depending on the @change parameter, not all items need to
 * be changed, but only some. Refer to the [enum@Sit.FilterChange]
 * documentation for details.
 *
 * This function is intended for implementers of `SitFilter`
 * subclasses and should not be called from other functions.
 */
void
sit_filter_changed (SitFilter       *self,
                    SitFilterChange  change)
{
  g_return_if_fail (SIT_IS_FILTER (self));

  g_signal_emit (self, signals[CHANGED], 0, change);
}

/*<private>
 * sit_filter_watch:
 * @self: a filter
 * @item: (type GObject) (transfer none): The item to watch
 *
 * Watches the the given @item for property changes.
 *
 * Callers are responsible to keep this watch as long as both
 * @self and @item are alive. To destroy the watch, use
 * sit_filter_unwatch.
 *
 * Returns: (transfer full) (nullable): the expression watch
 *
 * Since: 4.20
 */
gpointer
sit_filter_watch (SitFilter              *self,
                  gpointer                item,
                  SitFilterWatchCallback  callback,
                  gpointer                user_data,
                  GDestroyNotify          destroy)
{
  SitFilterClassPrivate *priv;
  SitFilterClass *class;

  g_return_val_if_fail (SIT_IS_FILTER (self), NULL);

  class = SIT_FILTER_GET_CLASS (self);
  priv = G_TYPE_CLASS_GET_PRIVATE (class, SIT_TYPE_FILTER, SitFilterClassPrivate);

  return priv->watch (self, item, callback, user_data, destroy);
}

/*<private>
 * sit_filter_unwatch:
 * @self: a filter
 * @watch: (transfer full): The item to watch
 *
 * Stops @watch. This is only called with what was previously returned
 * by [vfunc@Sit.Filter.watch].
 *
 * Since: 4.20
 */
void
sit_filter_unwatch (SitFilter *self,
                    gpointer   watch)
{
  SitFilterClassPrivate *priv;
  SitFilterClass *class;

  g_return_if_fail (SIT_IS_FILTER (self));
  g_return_if_fail (watch != NULL);

  class = SIT_FILTER_GET_CLASS (self);
  priv = G_TYPE_CLASS_GET_PRIVATE (class, SIT_TYPE_FILTER, SitFilterClassPrivate);

  priv->unwatch (self, watch);
}
