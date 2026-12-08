/*
 * Copyright © 2025 Igalia S.L.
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
 * Authors: Georges Basile Stavracas Neto <feaneron@igalia.com>
 */

#pragma once

#include "sitfilter.h"

#include <sit/sitexpression.h>

G_BEGIN_DECLS

/*<private>
 * SitFilterWatchCallback:
 * @item: (type GObject): the item to be watched
 * @user_data: user data
 *
 * User function that is called @item changes while being watches.
 *
 * Since: 4.20
 */
typedef void (*SitFilterWatchCallback) (gpointer item,
                                        gpointer user_data);

typedef struct _SitFilterClassPrivate
{
  /* private vfuncs */
  gpointer              (* watch)                               (SitFilter              *self,
                                                                 gpointer                item,
                                                                 SitFilterWatchCallback  watch_func,
                                                                 gpointer                user_data,
                                                                 GDestroyNotify          destroy);

  void                  (* unwatch)                             (SitFilter              *self,
                                                                 gpointer                watch);
} SitFilterClassPrivate;

gpointer sit_filter_watch (SitFilter              *self,
                           gpointer                item,
                           SitFilterWatchCallback  watch_func,
                           gpointer                user_data,
                           GDestroyNotify          destroy);

void sit_filter_unwatch (SitFilter *self,
                         gpointer   watch);

G_END_DECLS
