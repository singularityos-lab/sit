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

#include "sitcustomfilter.h"

#include "sittypebuiltins.h"

/**
 * SitCustomFilter:
 *
 * Determines whether to include items with a callback.
 */
struct _SitCustomFilter
{
  SitFilter parent_instance;

  SitCustomFilterFunc match_func;
  gpointer user_data;
  GDestroyNotify user_destroy;
};

G_DEFINE_TYPE (SitCustomFilter, sit_custom_filter, SIT_TYPE_FILTER)

static gboolean
sit_custom_filter_match (SitFilter *filter,
                         gpointer   item)
{
  SitCustomFilter *self = SIT_CUSTOM_FILTER (filter);

  if (!self->match_func)
    return TRUE;

  return self->match_func (item, self->user_data);
}

static SitFilterMatch
sit_custom_filter_get_strictness (SitFilter *filter)
{
  SitCustomFilter *self = SIT_CUSTOM_FILTER (filter);

  if (!self->match_func)
    return SIT_FILTER_MATCH_ALL;

  return SIT_FILTER_MATCH_SOME;
}

static void
sit_custom_filter_dispose (GObject *object)
{
  SitCustomFilter *self = SIT_CUSTOM_FILTER (object);

  if (self->user_destroy)
    self->user_destroy (self->user_data);

  G_OBJECT_CLASS (sit_custom_filter_parent_class)->dispose (object);
}

static void
sit_custom_filter_class_init (SitCustomFilterClass *class)
{
  SitFilterClass *filter_class = SIT_FILTER_CLASS (class);
  GObjectClass *object_class = G_OBJECT_CLASS (class);

  filter_class->match = sit_custom_filter_match;
  filter_class->get_strictness = sit_custom_filter_get_strictness;

  object_class->dispose = sit_custom_filter_dispose;
}

static void
sit_custom_filter_init (SitCustomFilter *self)
{
}

/**
 * sit_custom_filter_new:
 * @match_func: (nullable): function to filter items
 * @user_data: (nullable): user data to pass to @match_func
 * @user_destroy: destroy notify for @user_data
 *
 * Creates a new filter using the given function to filter items.
 *
 * If @match_func is `NULL`, the filter matches all items.
 *
 * If the filter func changes its filtering behavior,
 * [method@Sit.Filter.changed] needs to be called.
 *
 * Returns: a new `SitCustomFilter`
 **/
SitCustomFilter *
sit_custom_filter_new (SitCustomFilterFunc match_func,
                       gpointer            user_data,
                       GDestroyNotify      user_destroy)
{
  SitCustomFilter *result;

  result = g_object_new (SIT_TYPE_CUSTOM_FILTER, NULL);

  sit_custom_filter_set_filter_func (result, match_func, user_data, user_destroy);

  return result;
}

/**
 * sit_custom_filter_set_filter_func:
 * @self: a custom filter
 * @match_func: (nullable): function to filter items
 * @user_data: (nullable): user data to pass to @match_func
 * @user_destroy: destroy notify for @user_data
 *
 * Sets the function used for filtering items.
 *
 * If @match_func is `NULL`, the filter matches all items.
 *
 * If the filter func changes its filtering behavior,
 * [method@Sit.Filter.changed] needs to be called.
 *
 * If a previous function was set, its @user_destroy
 * will be called.
 */
void
sit_custom_filter_set_filter_func (SitCustomFilter     *self,
                                   SitCustomFilterFunc  match_func,
                                   gpointer             user_data,
                                   GDestroyNotify       user_destroy)
{
  g_return_if_fail (SIT_IS_CUSTOM_FILTER (self));
  g_return_if_fail (match_func || (user_data == NULL && !user_destroy));

  if (self->user_destroy)
    self->user_destroy (self->user_data);

  self->match_func = match_func;
  self->user_data = user_data;
  self->user_destroy = user_destroy;

  sit_filter_changed (SIT_FILTER (self), SIT_FILTER_CHANGE_DIFFERENT);
}
