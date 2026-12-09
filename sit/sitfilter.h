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

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/display.h>

G_BEGIN_DECLS

/**
 * SitFilterMatch:
 * @SIT_FILTER_MATCH_SOME: The filter matches some items,
 *   [method@Sit.Filter.match] may return true or false
 * @SIT_FILTER_MATCH_NONE: The filter does not match any item,
 *   [method@Sit.Filter.match] will always return false
 * @SIT_FILTER_MATCH_ALL: The filter matches all items,
 *   [method@Sit.Filter.match] will alays return true
 *
 * Describes the known strictness of a filter.
 *
 * Note that for filters where the strictness is not known,
 * `SIT_FILTER_MATCH_SOME` is always an acceptable value,
 * even if a filter does match all or no items.
 */
typedef enum {
  SIT_FILTER_MATCH_SOME = 0,
  SIT_FILTER_MATCH_NONE,
  SIT_FILTER_MATCH_ALL
} SitFilterMatch;

/**
 * SitFilterChange:
 * @SIT_FILTER_CHANGE_DIFFERENT: The filter change cannot be
 *   described with any of the other enumeration values
 * @SIT_FILTER_CHANGE_LESS_STRICT: The filter is less strict than
 *   it was before: All items that it used to return true
 *   still return true, others now may, too.
 * @SIT_FILTER_CHANGE_MORE_STRICT: The filter is more strict than
 *   it was before: All items that it used to return false
 *   still return false, others now may, too.
 *
 * Describes changes in a filter in more detail and allows objects
 * using the filter to optimize refiltering items.
 *
 * If you are writing an implementation and are not sure which
 * value to pass, `SIT_FILTER_CHANGE_DIFFERENT` is always a correct
 * choice.
 *
 * New values may be added in the future.
 */

/**
 * SIT_FILTER_CHANGE_DIFFERENT_REWATCH:
 *
 * Similar to [enum@Sit.FilterChange.DIFFERENT],
 * but signs that item watches should be recreated. This is used by
 * [class@Sit.FilterListModel] to keep the list up-to-date when items
 * change.
 *
 * Since: 4.20
 */

/**
 * SIT_FILTER_CHANGE_LESS_STRICT_REWATCH:
 *
 * Similar to [enum@Sit.FilterChange.LESS_STRICT],
 * but signs that item watches should be recreated. This is used by
 * [class@Sit.FilterListModel] to keep the list up-to-date when items
 * change.
 *
 * Since: 4.20
 */

/**
 * SIT_FILTER_CHANGE_MORE_STRICT_REWATCH:
 * Similar to [enum@Sit.FilterChange.MORE_STRICT],
 * but signs that item watches should be recreated. This is used by
 * [class@Sit.FilterListModel] to keep the list up-to-date when items
 * change.
 *
 * Since: 4.20
 */
typedef enum {
  SIT_FILTER_CHANGE_DIFFERENT = 0,
  SIT_FILTER_CHANGE_LESS_STRICT,
  SIT_FILTER_CHANGE_MORE_STRICT,
  SIT_FILTER_CHANGE_DIFFERENT_REWATCH,
  SIT_FILTER_CHANGE_LESS_STRICT_REWATCH,
  SIT_FILTER_CHANGE_MORE_STRICT_REWATCH,
} SitFilterChange;

#define SIT_TYPE_FILTER             (sit_filter_get_type ())

SIT_AVAILABLE_IN_ALL
G_DECLARE_DERIVABLE_TYPE (SitFilter, sit_filter, SIT, FILTER, GObject)

struct _SitFilterClass
{
  GObjectClass parent_class;

  gboolean              (* match)                               (SitFilter              *self,
                                                                 gpointer                item);

  /* optional */
  SitFilterMatch        (* get_strictness)                      (SitFilter              *self);

  /* Padding for future expansion */
  void (*_sit_reserved1) (void);
  void (*_sit_reserved2) (void);
  void (*_sit_reserved3) (void);
  void (*_sit_reserved4) (void);
  void (*_sit_reserved5) (void);
  void (*_sit_reserved6) (void);
  void (*_sit_reserved7) (void);
  void (*_sit_reserved8) (void);
};

SIT_AVAILABLE_IN_ALL
gboolean                sit_filter_match                        (SitFilter              *self,
                                                                 gpointer                item);
SIT_AVAILABLE_IN_ALL
SitFilterMatch          sit_filter_get_strictness               (SitFilter              *self);

/* for filter implementations */
SIT_AVAILABLE_IN_ALL
void                    sit_filter_changed                      (SitFilter              *self,
                                                                 SitFilterChange         change);


G_END_DECLS

